#!/bin/bash
# Copyright (C) 2026 The Android Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# ##############################################################################
# stresstest_setup.sh - SDV PubSub/RPC Stress Test Setup and Infrastructure
# ##############################################################################
#
# Description:
#   This script contains the general setup, configuration, and helper functions
#   for the SDV PubSub/RPC stress test. It handles argument parsing, ADB
#   connections, root access, environment setup, background data collection,
#   error handling, and cleanup. It also includes the generic 'run_test'
#   function which orchestrates the execution of a single test scenario using
#   provided callbacks. It is intended to be sourced by a main test logic script.
#
# Prerequisites:
#   1.  `adb` (Android Debug Bridge) installed and configured in your system PATH.
#   2.  For 1-VM mode: One Android target (device/emulator) running and accessible via ADB.
#       Set ADB_SERIAL1 below.
#   3.  For 2-VM mode: Two Android targets running and accessible via ADB.
#       Set ADB_SERIAL1 (for Source VM) and ADB_SERIAL2 (for Sink VM) below.
#   4.  Root access enabled on the target Android instance(s) via `adb root`.
#       The script will attempt to enable root access.
#   5.  The `com.android.sdv.sample.stresstest` Source and Sink services
#       must be installed and available on the target device(s). In 2-VM mode,
#       both services might need to be installed on both VMs, or at least the
#       Source on VM1 and Sink on VM2. Services log metrics using tags
#       'sdv_lm_source' and 'sdv_lm_sink'.
#       The services must respect the frequency properties:
#       - `persist.com.android.sdv.sample.stresstest.source.pub_frequency_hz`
#       - `persist.com.android.sdv.sample.stresstest.sink.rpc_frequency_hz`
#       (A value of 0 is assumed to mean "max speed / unlimited").
#   6.  The `sdv_service_bundle` command must be available in the target(s)'
#       shell environment for starting and stopping the test services.
#   7.  Standard Unix utilities (`grep`, `awk`, `sleep`, `top`, `ps`, `tail`, `killall`)
#       available on the target(s).
#   8.  If using `--cpueater`, the `/data/misc/cpueater` executable must exist
#       on the target VM(s).
#   9.  Networking between VMs must be configured correctly for 2-VM mode
#       if required by the SDV framework for service discovery and communication.
#
# Configuration:
#   - ADB_SERIAL1: Identifier for the target VM (1-VM mode) or the Source VM (2-VM mode).
#   - ADB_SERIAL2: Identifier for the Sink VM (2-VM mode only).
#   - TEST_DURATION: Duration (in seconds) for each individual test run (per frequency).
#   - PUBSUB_FREQUENCIES: Array of frequencies (Hz) to test for PubSub. 0 = Max speed.
#   - RPC_FREQUENCIES: Array of frequencies (Hz) to test for RPC. 0 = Max speed.
#   - OUTPUT_FILE: Path to the Markdown file where results will be saved.
#
# Notes:
#   - The script uses `set -e`, so it will exit immediately if any command fails
#     (except where explicitly handled with `|| true`).
#   - Logcat parsing relies on specific log message formats. Changes in the
#     application's logging might require adjustments to `awk`/`grep` commands.
#   - The script attempts `adb connect` and `adb root` at the beginning.
#   - The script overwrites the OUTPUT_FILE at the start of execution.
#   - This script is meant to be sourced, not executed directly.
#
# ##############################################################################

set -e

# ---------- CONFIGURATION ----------
ADB_SERIAL1="127.0.0.1:15555" # Used for 1-VM mode, and as Source VM in 2-VM mode
ADB_SERIAL2="127.0.0.1:15556" # Used as Sink VM in 2-VM mode
TEST_DURATION=20
CPUEATER_PATH="/data/misc/cpueater"
CPUEATER_SOURCE_PATH="$ANDROID_BUILD_TOP/out/target/product/sdv_core_arm64/system/bin/cpueater"
CPUEATER_INSTANCES=3
SOURCE_SERVICE="local-vm:com.android.sdv.sample.stresstest.Source/instance"
SINK_SERVICE="local-vm:com.android.sdv.sample.stresstest.Sink/instance"

# Frequencies to test (in Hz). 0 means unlimited/maximum speed.
# Adjust these arrays as needed.
PUBSUB_FREQUENCIES=(500 1000 2000 5000 10000 0)
RPC_FREQUENCIES=(50 100 200 500 1000 0)
INSTANCES=(1 2 3 5 10)

# --- Continuous Logging Configuration ---
TIMESTAMP_FORMAT="%Y%m%d_%H%M%S"
CONTINUOUS_LOG_DIR_BASE="continuous_logs"
CONTINUOUS_LOG_DIR="${CONTINUOUS_LOG_DIR_BASE}_$(date +$TIMESTAMP_FORMAT)"
OUTPUT_FILE="${CONTINUOUS_LOG_DIR}/stress_test_results.md"
CONTINUOUS_POLL_INTERVAL=60 # In seconds (e.g., 60 for every minute)
SERVICE_MONITOR_POLL_INTERVAL=15 # In seconds, how often to check if Source/Sink services are running
CRITICAL_ERROR_LOG_FILE="" # Will be set after CONTINUOUS_LOG_DIR is created

# --- Specific Dumpsys Services to collect ---
DUMPSYS_SERVICES=(
  "google.sdv.data_tunnel.IAgentService/default"
  "google.sdv.mesh.IMeshStatus/default"
  "google.sdv.lifecycle.ILifecycleManager/default"
  "google.sdv.lifecycle.internal.IServiceManager/default"
  "google.sdv.rpc.IRpcAgent/default"
  "google.sdv.service_discovery.discovery.IServiceDiscoveryAgent/default"
  "google.sdv.service_discovery.discovery.IServiceRegistrationAgent/default"
  "google.sdv.service_discovery.discovery.ITransportSupportAgent/default"
)

# --------- END CONFIGURATION --------

# --- Global PIDs for background data collectors ---
BG_LOGCAT_PIDS=()
BG_STATS_PIDS=()
SERVICE_MONITOR_PIDS=() # PIDs for service health monitors

# --- Function Definition for CPUEater ---
start_cpueater() {
  if [ "$RUN_CPUEATER" = true ]; then
    echo "Starting $CPUEATER_INSTANCES cpueater instances on each VM..."
    for (( i=1; i<=CPUEATER_INSTANCES; i++ )); do
      $ADB_CMD_SOURCE shell "$CPUEATER_PATH &"
      if [ "$MODE" == "2vm" ]; then
        $ADB_CMD_SINK shell "$CPUEATER_PATH &"
      fi
    done
    sleep 1 # Give cpueater a moment to start
  fi
}

stop_cpueater() {
  if [ "$RUN_CPUEATER" = true ]; then
    echo "Stopping cpueater instances..."
    $ADB_CMD_SOURCE shell "killall cpueater || true"
    if [ "$MODE" == "2vm" ]; then
      $ADB_CMD_SINK shell "killall cpueater || true"
    fi
    sleep 1 # Give system time to react to killall
  fi
}

build_cpueater() {
  echo "Building cpueater module using 'm cpueater'..."
  m cpueater
  BUILD_STATUS=$? # Capture the exit status of the build command

  if [[ $BUILD_STATUS -ne 0 ]]; then
    echo "Error: Building cpueater module failed with exit status $BUILD_STATUS."
    exit 1 # Exit if the build failed
  fi
  echo "Build command finished."
  # --- Verify the source file exists after building ---
  if [[ ! -f "$CPUEATER_SOURCE_PATH" ]]; then
    echo "Error: Build reported success, but the source file was not found at $CPUEATER_SOURCE_PATH."
    echo "Please verify your build configuration and output directory."
    exit 1 # Exit if the source file isn't there
  fi
}

ensure_cpueater_on_device() {
  local adb_shell_cmd="$1"
  local vm_name="$2"

  # Check if the file exists on the device
  if $adb_shell_cmd shell "[[ -e "$CPUEATER_PATH" && -x "$CPUEATER_PATH" ]]"; then
    echo "$CPUEATER_PATH exists on $vm_name."
  else
    # File does NOT exist on the device
    echo "$CPUEATER_PATH does NOT exist on $vm_name. Attempting to push it."
    # --- Check if ANDROID_BUILD_TOP is set ---
    if [[ -z "$ANDROID_BUILD_TOP" ]]; then
      echo "Error: ANDROID_BUILD_TOP environment variable is not set."
      echo "Cannot determine the source path for cpueater."
      echo "Please source your Android build environment setup script (e.g., 'source build/envsetup.sh')."
      exit 1 # Exit with an error code
    fi

    # --- Attempt to push the file to the device ---
    echo "Pushing $CPUEATER_SOURCE_PATH to $CPUEATER_PATH via adb..."

    $adb_shell_cmd push "$CPUEATER_SOURCE_PATH" "$CPUEATER_PATH"
    PUSH_STATUS=$? # Capture the exit status of the adb push command

    if [[ $PUSH_STATUS -ne 0 ]]; then
      echo "Error: adb push failed with exit status $PUSH_STATUS."
      echo "Ensure your device is connected ('adb devices') and you have appropriate permissions (/data/misc might require root)."
      exit 1 # Exit if the push failed
    else
      echo "adb push successful."
      # --- Optional: Re-check if the file is now there and executable ---
      echo "Verifying $CPUEATER_PATH after push..."
      if $adb_shell_cmd shell "[[ -e "$CPUEATER_PATH" && -x "$CPUEATER_PATH" ]]"; then
        echo "Verification successful: $CPUEATER_PATH now exists and is executable."
      else
        echo "Warning: adb push reported success, but $CPUEATER_PATH is still missing or not executable."
        echo "This could be a permission issue on the device. Try 'adb shell chmod +x $CPUEATER_PATH'."
      fi
    fi
  fi
}


# --- Continuous Logcat Collection Functions ---
start_continuous_logcat() {
    local vm_name_suffix="$1"
    local adb_cmd="$2"
    local adb_serial="$3"
    local serial_for_filename=$(echo "$adb_serial" | tr ':' '_')
    local log_file="${CONTINUOUS_LOG_DIR}/logcat_${vm_name_suffix}_${serial_for_filename}_$(date +$TIMESTAMP_FORMAT).log"

    echo "Starting continuous logcat for ${vm_name_suffix} (${adb_serial}) to ${log_file}..."
    $adb_cmd logcat -c
    nohup $adb_cmd logcat -v time > "$log_file" 2>&1 &
    BG_LOGCAT_PIDS+=($!)
    echo "Continuous logcat for ${vm_name_suffix} started with PID $!."
}

stop_continuous_logcat() {
    echo "Stopping continuous logcat collectors..."
    if [ ${#BG_LOGCAT_PIDS[@]} -gt 0 ]; then
        for pid in "${BG_LOGCAT_PIDS[@]}"; do
            echo "Killing logcat process $pid..."
            kill "$pid" || echo "WARN: Process $pid already stopped or failed to kill."
        done
        BG_LOGCAT_PIDS=()
    else
        echo "No continuous logcat PIDs to stop."
    fi
}

# --- Periodic System Stats Collection Functions ---
start_periodic_system_stats() {
    local vm_name_suffix="$1"
    local adb_cmd="$2"
    local adb_serial="$3"
    local serial_for_filename=$(echo "$adb_serial" | tr ':' '_')

    local stats_loop_log="${CONTINUOUS_LOG_DIR}/periodic_stats_control_${vm_name_suffix}_${serial_for_filename}.log"
    echo "Starting periodic system stats collection for ${vm_name_suffix} ($adb_serial). Loop log: $stats_loop_log"

    (
        set +e
        echo "Periodic stats collector for $vm_name_suffix ($adb_serial) (PID $$) started at $(date)"
        while true; do
            local current_ts_loop
            current_ts_loop=$(date +"%Y-%m-%d %H:%M:%S")
            echo "[$current_ts_loop] Collecting stats for $vm_name_suffix ($adb_serial)..."

            local procrank_log="${CONTINUOUS_LOG_DIR}/procrank_${vm_name_suffix}_${serial_for_filename}.log"
            echo "[$current_ts_loop] --- procrank ---" >> "$procrank_log"
            $adb_cmd shell procrank >> "$procrank_log" 2>&1 || echo "[$current_ts_loop] WARN: Failed to get procrank for $vm_name_suffix ($adb_serial)"

            # --- Dumpsys for specific services ---
            for service_name in "${DUMPSYS_SERVICES[@]}"; do
                local safe_service_name=$(echo "$service_name" | tr '/' '_' | tr '.' '_') # Make filename safe
                local dumpsys_service_log="${CONTINUOUS_LOG_DIR}/dumpsys_${safe_service_name}_${vm_name_suffix}_${serial_for_filename}.log"
                echo "[$current_ts_loop] --- dumpsys $service_name ---" >> "$dumpsys_service_log"
                $adb_cmd shell dumpsys "$service_name" >> "$dumpsys_service_log" 2>&1 || echo "[$current_ts_loop] WARN: Failed to get dumpsys for $service_name on $vm_name_suffix ($adb_serial)"
            done

            local top_log="${CONTINUOUS_LOG_DIR}/top_Hbn1_${vm_name_suffix}_${serial_for_filename}.log"
            echo "[$current_ts_loop] --- top -Hbn1 ---" >> "$top_log"
            $adb_cmd shell top -Hbn1 >> "$top_log" 2>&1 || echo "[$current_ts_loop] WARN: Failed to get top for $vm_name_suffix ($adb_serial)"

            sleep "$CONTINUOUS_POLL_INTERVAL"
        done
    ) > "$stats_loop_log" 2>&1 &
    BG_STATS_PIDS+=($!)
    echo "Periodic system stats collector for ${vm_name_suffix} started with PID $!."
}

stop_periodic_system_stats() {
    echo "Stopping periodic system stats collectors..."
    if [ ${#BG_STATS_PIDS[@]} -gt 0 ]; then
        for pid in "${BG_STATS_PIDS[@]}"; do
            echo "Killing stats collector process $pid and its children (sleep)..."
            pkill -P "$pid" || echo "WARN: No children to kill for $pid, or pkill failed."
            kill "$pid" || echo "WARN: Process $pid already stopped or failed to kill."
        done
        BG_STATS_PIDS=()
    else
        echo "No periodic system stats PIDs to stop."
    fi
}

# --- Service Monitoring Functions ---
_start_single_service_monitor() {
    local monitor_target_desc="$1"      # e.g., "Source service on VM1"
    local adb_cmd_monitor="$2"          # e.g., $ADB_CMD_SOURCE
    local adb_serial_monitor="$3"       # e.g., $ADB_SERIAL1
    local service_grep_pattern="$4"     # e.g., "'Source:instance'" (pass with single quotes for exact match)

    # Remove single quotes from the pattern for use in the grep command itself, as they are for shell interpretation.
    local clean_grep_pattern=$(echo "$service_grep_pattern" | sed "s/'//g")
    local safe_desc=$(echo "$monitor_target_desc" | tr ' /:' '_') # Sanitize for filename
    local safe_serial=$(echo "$adb_serial_monitor" | tr ':' '_')
    local monitor_log_file="${CONTINUOUS_LOG_DIR}/service_monitor_${safe_desc}_${safe_serial}.log"

    echo "Starting service monitor for $monitor_target_desc ($adb_serial_monitor). Log: $monitor_log_file"
    (
        set +e # Do not exit subshell on grep non-zero, we handle it
        echo "[$(date)] Service monitor for $monitor_target_desc ($adb_serial_monitor) (PID $$) started." >> "$monitor_log_file"
        while true; do
            # Check if the service process is running using ps and grep
            # The command `ps -A | grep ... | grep -v grep` will output lines if found.
            # If `grep` finds nothing, it exits with 1.
            output=$($adb_cmd_monitor shell "ps -A | grep $clean_grep_pattern | grep -v grep")
            adb_status=$? # Status of the adb shell command itself (includes pipe status)

            # If adb command failed OR grep found nothing (output is empty)
            if [ $adb_status -ne 0 ] || [ -z "$output" ]; then
                local reason="process not found in 'ps -A' output"
                if [ $adb_status -ne 0 ] && [ -z "$output" ]; then
                    reason="adb command failed (exit code $adb_status) or process not found"
                elif [ $adb_status -ne 0 ]; then
                     reason="adb command failed (exit code $adb_status) while checking process"
                fi

                echo "[$(date)] CRITICAL: Monitored service ($clean_grep_pattern) on $adb_serial_monitor: $reason. Signaling main script." | tee -a "$monitor_log_file"
                echo kill -USR1 $$
                kill -USR1 $$ # Signal the main script to trigger trap
                exit 1  # Terminate this monitor subshell
            fi
            sleep "$SERVICE_MONITOR_POLL_INTERVAL"
        done
    ) >> "$monitor_log_file" 2>&1 & # Append all output from subshell to its log

    SERVICE_MONITOR_PIDS+=($!)
    echo "Service monitor for $monitor_target_desc started with PID $!."
}

stop_all_service_monitors() {
    echo "Stopping all active service monitors..."
    if [ ${#SERVICE_MONITOR_PIDS[@]} -gt 0 ]; then
        for pid in "${SERVICE_MONITOR_PIDS[@]}"; do
            echo "Stopping service monitor (PID: $pid)..."
            pkill -P "$pid" || echo "WARN: No children to kill for service monitor PID $pid."
            kill "$pid" || echo "WARN: Service monitor PID $pid already stopped or failed to kill."
        done
        SERVICE_MONITOR_PIDS=() # Clear the array
    else
        echo "No active service monitors to stop."
    fi
}


# --- Helper function for generating a single bugreport ---
_generate_single_bug_report() {
    local vm_id_str="$1"
    local adb_cmd_for_bugreport="$2"
    local adb_serial_for_bugreport="$3"
    local timestamp_for_bugreport="$4"

    echo "Generating bugreport for $vm_id_str ($adb_serial_for_bugreport)..." | tee -a "$CRITICAL_ERROR_LOG_FILE"
    local safe_serial=$(echo "$adb_serial_for_bugreport" | tr ':' '_')
    local bugreport_file="${CONTINUOUS_LOG_DIR}/bugreport_${vm_id_str}_${safe_serial}_${timestamp_for_bugreport}.zip"
    local bugreport_gen_log="${CONTINUOUS_LOG_DIR}/bugreport_${vm_id_str}_${safe_serial}_generation.log"

    $adb_cmd_for_bugreport bugreport "$bugreport_file" > "$bugreport_gen_log" 2>&1 || \
        echo "ERROR: Failed to generate bugreport for $vm_id_str ($adb_serial_for_bugreport). See $bugreport_gen_log" | tee -a "$CRITICAL_ERROR_LOG_FILE"

    if [ -f "$bugreport_file" ]; then
        echo "Bugreport for $vm_id_str ($adb_serial_for_bugreport) saved to: $bugreport_file" | tee -a "$CRITICAL_ERROR_LOG_FILE"
    else
        echo "Bugreport for $vm_id_str ($adb_serial_for_bugreport) was NOT created successfully." | tee -a "$CRITICAL_ERROR_LOG_FILE"
    fi
}

# --- Bugreport Generation Function ---
generate_bug_reports() {
    local ts_bugreport
    ts_bugreport=$(date +"%Y%m%d_%H%M%S")

    _generate_single_bug_report "vm1" "$ADB_CMD_SOURCE" "$ADB_SERIAL1" "$ts_bugreport"

    if [ "$MODE" == "2vm" ]; then
        _generate_single_bug_report "vm2" "$ADB_CMD_SINK" "$ADB_SERIAL2" "$ts_bugreport"
    fi
}

# --- Error Exit Handler ---
error_exit_handler() {
    set +e
    trap - USR1

    if [ -z "$CRITICAL_ERROR_LOG_FILE" ] && [ -d "$CONTINUOUS_LOG_DIR" ]; then
        CRITICAL_ERROR_LOG_FILE="${CONTINUOUS_LOG_DIR}/critical_error.log"
    elif [ -z "$CRITICAL_ERROR_LOG_FILE" ]; then
        CRITICAL_ERROR_LOG_FILE="critical_error_fallback_$(date +$TIMESTAMP_FORMAT).log"
        echo "FALLBACK: CONTINUOUS_LOG_DIR not available, using $CRITICAL_ERROR_LOG_FILE"
    fi

    echo "" | tee -a "$CRITICAL_ERROR_LOG_FILE"
    echo "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" | tee -a "$CRITICAL_ERROR_LOG_FILE"
    echo "CRITICAL ERROR: Script failed!" | tee -a "$CRITICAL_ERROR_LOG_FILE"
    echo "Timestamp: $(date)" | tee -a "$CRITICAL_ERROR_LOG_FILE"
    echo "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" | tee -a "$CRITICAL_ERROR_LOG_FILE"
    echo "" | tee -a "$CRITICAL_ERROR_LOG_FILE"

    echo "Attempting to generate bugreport(s) due to failure..." | tee -a "$CRITICAL_ERROR_LOG_FILE"
    generate_bug_reports

    echo "Attempting to clean up background data collectors due to failure..." | tee -a "$CRITICAL_ERROR_LOG_FILE"
    cleanup_background_collectors # This will now also stop service monitors

    echo "Exiting due to critical error. Check $CRITICAL_ERROR_LOG_FILE for details."
    exit 1
}

# --- Cleanup function for background processes ---
cleanup_background_collectors() {
    echo "Cleaning up background data collectors..."
    set +e
    stop_all_service_monitors # Stop service monitors first
    stop_continuous_logcat
    stop_periodic_system_stats
    set -e
}

# --- Argument Parsing ---
MODE=""
RUN_CPUEATER=false
ENABLE_RESTARTS=false
LOG_ONLY_MODE=false

print_usage() {
  echo "Usage: $0 --mode <1vm|2vm> [--cpueater] [--start-stop] [--log-only]"
  echo "  --mode <1vm|2vm> : Specify single or dual VM mode (required)."
  echo "  --cpueater       : Run $CPUEATER_INSTANCES instances of $CPUEATER_PATH during tests (optional)."
  echo "  --start-stop     : Enable continuous service restarts during tests (optional)."
  echo "  --log-only       : Collect logs without starting stress test service bundles (optional, skips other tests)."
}

while [[ $# -gt 0 ]]; do
  key="$1"
  case $key in
    --mode)
      if [[ -z "$2" || "$2" == --* ]]; then
        echo "Error: --mode requires an argument (1vm or 2vm)." >&2
        print_usage
        exit 1
      fi
      MODE="$2"
      shift # past argument
      shift # past value
      ;;
    --cpueater)
      RUN_CPUEATER=true
      shift # past argument
      ;;
    --start-stop)
      ENABLE_RESTARTS=true
      shift # past argument
      ;;
    --log-only)
      LOG_ONLY_MODE=true
      shift # past argument
      ;;
    -h|--help)
      print_usage
      exit 0
      ;;
    *)    # unknown option
      echo "Error: Unknown option: $1" >&2
      print_usage
      exit 1
      ;;
  esac
done

# Validate MODE
if [[ -z "$MODE" ]]; then
  echo "Error: --mode is required." >&2
  print_usage
  exit 1
fi
if [[ "$MODE" != "1vm" && "$MODE" != "2vm" ]]; then
  echo "Error: Invalid mode specified ('$MODE'). Use '1vm' or '2vm'." >&2
  print_usage
  exit 1
fi

# --- Define ADB Commands based on Mode ---
ADB_CMD_SOURCE="adb -s $ADB_SERIAL1"
ADB_CMD_SINK="" # Initialize

if [ "$MODE" == "1vm" ]; then
  ADB_CMD_SINK="$ADB_CMD_SOURCE" # Both commands target the same VM
  echo "Target VM (Source & Sink): $ADB_SERIAL1"
else # 2vm mode
  ADB_CMD_SINK="adb -s $ADB_SERIAL2"
  echo "Target VM (Source): $ADB_SERIAL1"
  echo "Target VM (Sink):   $ADB_SERIAL2"
fi

echo "Running in $MODE mode."

if [ "$RUN_CPUEATER" = true ]; then
  echo "CPU Eater enabled (Path: $CPUEATER_PATH, Instances: $CPUEATER_INSTANCES)."
  echo "Checking for $CPUEATER_PATH..."

  # Check if cpueater was built
  if [[ ! -x "$CPUEATER_SOURCE_PATH" ]]; then
    build_cpueater
  fi

  # Check if cpueater in on the VMs
  ensure_cpueater_on_device "$ADB_CMD_SOURCE" "VM1"
  if [ "$MODE" == "2vm" ]; then
    ensure_cpueater_on_device "$ADB_CMD_SINK" "VM2"
  fi
fi

# --- Initial ADB Connection and Root ---
echo "Attempting to connect to target(s)..."
$ADB_CMD_SOURCE connect "$ADB_SERIAL1" || true
if [ "$MODE" == "2vm" ]; then
  $ADB_CMD_SINK connect "$ADB_SERIAL2" || true
fi
sleep 1

echo "Attempting to get adb root access on target(s)..."
$ADB_CMD_SOURCE root
if [ "$MODE" == "2vm" ]; then
  $ADB_CMD_SINK root
fi
sleep 3 # Give adb(s) a moment to restart in root mode

# --- Initial Reset (for infrastructure, not test specific properties) ---
echo "Ensure that cpueater is not running on target(s)..."
$ADB_CMD_SOURCE shell killall cpueater || true
$ADB_CMD_SINK   shell killall cpueater || true

echo "Stopping previously started instances of Source and Sink..."
max_instances=$(printf "%s\n" "${INSTANCES[@]}" | sort -nr | head -n1)
for (( i=1; i<=max_instances; i++ )); do
  $ADB_CMD_SOURCE shell sdv_service_bundle destroy "$SOURCE_SERVICE$i" || true
  $ADB_CMD_SINK   shell sdv_service_bundle destroy "$SINK_SERVICE$i"   || true
done

echo "Clearing logcat buffer(s)..."
$ADB_CMD_SOURCE logcat -c
if [ "$MODE" == "2vm" ]; then
  $ADB_CMD_SINK logcat -c
fi

# --- Create continuous log directory ---
echo "Creating continuous log directory: $CONTINUOUS_LOG_DIR"
mkdir -p "$CONTINUOUS_LOG_DIR"
CRITICAL_ERROR_LOG_FILE="${CONTINUOUS_LOG_DIR}/critical_error.log"

echo "Initializing output file: $OUTPUT_FILE"
# Create or truncate the output file
echo "# Stress Test Results" > "$OUTPUT_FILE"
echo "" >> "$OUTPUT_FILE"
cat << EOF >> "$OUTPUT_FILE"

**Mode:** $MODE $([ "$RUN_CPUEATER" = true ] && echo " (with cpueater)") $([ "$ENABLE_RESTARTS" = true ] && echo " (with restarts)") $([ "$LOG_ONLY_MODE" = true ] && echo " (log-only)")
**Date:** $(date)
**Duration per Test:** ${TEST_DURATION}s
**Continuous Polling Interval:** ${CONTINUOUS_POLL_INTERVAL}s
**Service Monitor Polling Interval:** ${SERVICE_MONITOR_POLL_INTERVAL}s
**Continuous Logs Directory:** ${CONTINUOUS_LOG_DIR}

| Test Type | Msg Size | Instances | Target Freq (Hz) | Sent (msg/s) | Recv (msg/s) | Latency (ns) | Loss (%) |
|-----------|----------|-----------|------------------|--------------|--------------|--------------|----------|
EOF

# --- Combined Function Definition for PubSub and RPC Tests ---
# Parameters: test_type, test_name, source_prop, sink_prop, duration, message_size_label, subscription_type,
#             frequency, instances, set_freq_cb, start_services_cb, during_test_action_cb, collect_metrics_cb, reset_freq_cb
run_test() {
  # Define local variables for parameters for clarity and safety
  local test_type="$1"          # "PubSub" or "RPC"
  local test_name="$2"
  local source_prop="$3"
  local sink_prop="$4"
  local duration="$5"
  local message_size_label="$6" # "small" or "large"
  local subscription_type="$7"  # "Subscriber" or "Observer" (only used for PubSub)
  local frequency="$8"
  local instances="$9"
  local set_freq_cb="${10}"
  local start_services_cb="${11}"
  local during_test_action_cb="${12}"
  local collect_metrics_cb="${13}"
  local reset_freq_cb="${14}"

  local freq_label="${frequency}Hz"
  if [[ "$frequency" == "0" ]]; then freq_label="Max Speed"; fi

  echo "-----------------------------------------------"
  echo "Starting Test:   $test_name"
  echo "VM Mode:         $MODE"
  echo "Test Type:       $test_type"
  echo "Source Property: $source_prop (on $ADB_SERIAL1)"
  echo "Sink Property:   $sink_prop (on ${ADB_SERIAL2:-$ADB_SERIAL1})"
  if [[ "$test_type" == "PubSub" ]]; then
    echo "Subscription:    $subscription_type"
  fi
  echo "Target Freq:     $freq_label"
  echo "Instances:       $instances"
  echo "Duration:        $duration seconds"
  [ "$RUN_CPUEATER" = true ] && echo "CPU Eater:       Enabled"
  [ "$ENABLE_RESTARTS" = true ] && echo "Restart Bundles: Enabled"
  echo "-----------------------------------------------"

  # Setup
  echo "Setting up properties..."
  $ADB_CMD_SOURCE shell setprop "$source_prop" true
  $ADB_CMD_SINK   shell setprop "$sink_prop" true

  echo "Setting frequency to $frequency Hz..."
  "$set_freq_cb" "$frequency" # Call specific frequency setter

  echo "Starting services..."
  for (( i=1; i<=$instances; i++ )); do
    $ADB_CMD_SOURCE shell sdv_service_bundle destroy "$SOURCE_SERVICE""$i" || echo "Check: No other Source service running."
    $ADB_CMD_SINK   shell sdv_service_bundle destroy "$SINK_SERVICE""$i"   || echo "Check: No other Sink service running."
  done

  $ADB_CMD_SOURCE shell sdv_service_bundle destroy "$SOURCE_SERVICE" || echo "Check: No other Source service running."
  $ADB_CMD_SINK   shell sdv_service_bundle destroy "$SINK_SERVICE"   || echo "Check: No other Sink service running."

  "$start_services_cb" "$SOURCE_SERVICE" "$SINK_SERVICE" "$instances" # Call specific service starter

  if [ "$LOG_ONLY_MODE" = false ]; then
    # Start service monitors
    _start_single_service_monitor "Source service on VM1 ($test_type)" "$ADB_CMD_SOURCE" "$ADB_SERIAL1" "'Source:instance'"
    if [ "$MODE" == "2vm" ]; then
      _start_single_service_monitor "Sink service on VM2 ($test_type)" "$ADB_CMD_SINK" "$ADB_SERIAL2" "'Sink:instance'"
    elif [ "$ADB_CMD_SINK" == "$ADB_CMD_SOURCE" ]; then # 1VM mode, Sink is on VM1
      _start_single_service_monitor "Sink service on VM1 ($test_type)" "$ADB_CMD_SOURCE" "$ADB_SERIAL1" "'Sink:instance'"
    fi
  fi

  # Start continuous data collection for this test run
  echo "Starting continuous data collectors for $test_type test: $test_name..."
  start_continuous_logcat "vm1_source_${test_type,,}" "$ADB_CMD_SOURCE" "$ADB_SERIAL1"
  start_periodic_system_stats "vm1_source_${test_type,,}" "$ADB_CMD_SOURCE" "$ADB_SERIAL1"
  if [ "$MODE" == "2vm" ]; then
    start_continuous_logcat "vm2_sink_${test_type,,}" "$ADB_CMD_SINK" "$ADB_SERIAL2"
    start_periodic_system_stats "vm2_sink_${test_type,,}" "$ADB_CMD_SINK" "$ADB_SERIAL2"
  fi

  start_cpueater

  # Start during-test callback
  local during_test_action_pid=""
  if [[ -n "$during_test_action_cb" && "$during_test_action_cb" != "no_during_test_action" ]]; then
    echo "Starting during-test action callback: $during_test_action_cb"
    local during_test_action_log="${CONTINUOUS_LOG_DIR}/during_test_action_${message_size_label}_${frequency}hz.log"
    "$during_test_action_cb" "$ADB_CMD_SOURCE" "$ADB_CMD_SINK" "$SOURCE_SERVICE" "$SINK_SERVICE" "$instances" > "$during_test_action_log" 2>&1 &
    during_test_action_pid=$!
    echo "During-test action started with PID $during_test_action_pid."
  fi

  # Execute for specified duration
  echo "Running test for $duration seconds..."
  sleep "$duration" & wait $!

  # Cleanup during-test action if it was started
  if [[ -n "$during_test_action_pid" ]]; then
    echo "Stopping during-test action (PID: $during_test_action_pid)..."
    # Try to kill the process group first (assuming setsid was used in callback)
    kill -TERM "-$during_test_action_pid" >/dev/null 2>&1 || true
    # Try to kill the main PID directly
    kill -TERM "$during_test_action_pid" >/dev/null 2>&1 || true
    sleep 2 # Give a moment for graceful shutdown
    if ps -p "$during_test_action_pid" > /dev/null; then
        echo "During-test action PID $during_test_action_pid still alive. Sending SIGKILL."
        kill -KILL "-$during_test_action_pid" >/dev/null 2>&1 || true # Kill process group
        kill -KILL "$during_test_action_pid" >/dev/null 2>&1 || true   # Kill main PID
    fi
    echo "During-test action stopped."
    during_test_action_pid=""
  fi

  if [ "$LOG_ONLY_MODE" = false ]; then
    # Stop service monitors if test completed normally
    stop_all_service_monitors
  fi

  # Stop continuous data collection for this test run
  echo "Stopping continuous data collectors for $test_type test: $test_name..."
  local current_logcat_pids_to_stop=("${BG_LOGCAT_PIDS[@]}"); BG_LOGCAT_PIDS=()
  local current_stats_pids_to_stop=("${BG_STATS_PIDS[@]}"); BG_STATS_PIDS=()
  set +e
  for pid in "${current_logcat_pids_to_stop[@]}"; do kill "$pid" || echo "WARN: Logcat $pid already stopped for $test_name."; done
  for pid in "${current_stats_pids_to_stop[@]}"; do pkill -P "$pid"; kill "$pid" || echo "WARN: Stats $pid already stopped for $test_name."; done
  set -e

  # Collect metrics
  echo "Collecting metrics..."
  local log_output=""
  local source_filters=""
  local sink_filters=""

  for i in $(seq 1 "$instances"); do
    source_filters+=" com_android_sdv_sample_stresstest_Source_instance${i}:I"
    sink_filters+=" com_android_sdv_sample_stresstest_Sink_instance${i}:I"
  done
  if [ "$MODE" == "1vm" ]; then
      log_output=$($ADB_CMD_SOURCE logcat -d *:F $source_filters $sink_filters)
  else # 2vm
      # Combine logs from both VMs. Ordering might not be perfectly chronological.
      log_output=$($ADB_CMD_SOURCE logcat -d *:F $source_filters $sink_filters; \
                   $ADB_CMD_SINK logcat -d *:F $source_filters $sink_filters)
  fi

  "$collect_metrics_cb" "$message_size_label" "$instances" "$freq_label" "$log_output" "$subscription_type" # Call specific metric collector

  stop_cpueater # Stop cpueater after test duration and other log collections

  # Reset / Teardown
  echo "Cleaning up services and properties..."
  for (( i=1; i<=$instances; i++ )); do
    $ADB_CMD_SOURCE shell sdv_service_bundle destroy "$SOURCE_SERVICE""$i" || echo "Source service destroy failed or already stopped."
    $ADB_CMD_SINK   shell sdv_service_bundle destroy "$SINK_SERVICE""$i"   || echo "Sink service destroy failed or already stopped."
  done
  $ADB_CMD_SOURCE shell setprop "$source_prop" false
  $ADB_CMD_SINK   shell setprop "$sink_prop" false

  echo "Resetting frequency properties to 0..."
  "$reset_freq_cb" # Call specific frequency resetter

  # Clear logcat buffer for next potential run
  echo "Clearing logcat buffer(s)..."
  $ADB_CMD_SOURCE logcat -c
  if [ "$MODE" == "2vm" ]; then
    $ADB_CMD_SINK logcat -c
  fi

  echo "-----------------------------------------------"
  echo "Finished Test: $test_name"
  echo "-----------------------------------------------"
  echo # Add a blank line for separation
}

# --- Set up ERR trap ---
trap 'error_exit_handler' USR1

# --- Trap EXIT, SIGINT, SIGTERM for cleanup ---
trap 'echo "EXIT trap activated. Cleaning up..."; cleanup_background_collectors' EXIT
trap 'echo "SIGINT trap activated. Cleaning up and exiting..."; cleanup_background_collectors; exit 130' SIGINT
trap 'echo "SIGTERM trap activated. Cleaning up and exiting..."; cleanup_background_collectors; exit 143' SIGTERM

echo "Setup complete. Ready to run tests."