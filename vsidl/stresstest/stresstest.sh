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
# stresstest.sh - SDV PubSub/RPC Stress Test Logic
# ##############################################################################
#
# Description:
#   This script contains the core test logic for running PubSub and RPC stress
#   tests. It sources the stresstest_setup.sh script for infrastructure
#   and configuration, defines test-specific callback functions, and executes
#   the test scenarios.
#
# Usage:
#   bash stresstest.sh --mode <1vm|2vm> [--cpueater] [--start-stop] [--log-only]
#
#   Examples:
#     bash stresstest.sh --mode 1vm
#     bash stresstest.sh --mode 2vm
#     bash stresstest.sh --mode 1vm --cpueater
#     bash stresstest.sh --mode 2vm --cpueater --start-stop
#     bash stresstest.sh --mode 2vm --log-only
#
# Prerequisites:
#   - stresstest_setup.sh must be present in the same directory and sourced
#     at the beginning of this script.
#   - All prerequisites listed in stresstest_setup.sh must be met.
#
# ##############################################################################

# Source the setup and infrastructure script
source stresstest_setup.sh

# Check if sourcing was successful
if [ -z "$MODE" ]; then
    echo "Error: Failed to source stresstest_setup.sh. MODE variable is not set."
    echo "Ensure stresstest_setup.sh is in the same directory and executable."
    exit 1
fi

# --- Reset test-specific properties ---
echo "Resetting all test properties on target(s)..."
# PubSub
$ADB_CMD_SOURCE shell setprop persist.com.android.sdv.sample.stresstest.source.pub_small false
$ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.sink.sub_small false
$ADB_CMD_SOURCE shell setprop persist.com.android.sdv.sample.stresstest.source.pub_large false
$ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.sink.sub_large false
$ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.sink.use_subscriber false
# RPC
$ADB_CMD_SOURCE shell setprop persist.com.android.sdv.sample.stresstest.source.rpc_small false
$ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_small false
$ADB_CMD_SOURCE shell setprop persist.com.android.sdv.sample.stresstest.source.rpc_large false
$ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_large false
# Frequency Properties (reset to max speed)
$ADB_CMD_SOURCE shell setprop persist.com.android.sdv.sample.stresstest.source.pub_frequency_hz 0
$ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_frequency_hz 0

# --- Callback Functions for Test Type Specific Logic ---

# Callback to set the frequency property for PubSub
set_pubsub_frequency_prop_callback() {
    local frequency="$1"
    $ADB_CMD_SOURCE shell setprop persist.com.android.sdv.sample.stresstest.source.pub_frequency_hz "$frequency"
}

# Callback to start services in the correct order for PubSub
start_pubsub_services_callback() {
    local source_service="$1"
    local sink_service="$2"
    local instances="$3"

    for (( i=1; i<=$instances; i++ )); do
      $ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.source.instance_name instance"$i"
      # Start Sink first as Source might depend on it for discovery
      $ADB_CMD_SINK   shell sdv_service_bundle start "$sink_service""$i"
      sleep 1 # Give sink a moment
      $ADB_CMD_SOURCE shell sdv_service_bundle start "$source_service""$i"
      sleep 3 # Give services a moment to fully start up and potentially discover each other
    done
}

# Callback to collect metrics and format output for PubSub
collect_pubsub_metrics_callback() {
    local message_size_label="$1"
    local instances="$2"
    local freq_label="$3"
    local log_output="$4"
    local subscription_type="$5"

    # Note: Parsing assumes combined logs work. May need refinement if specific per-VM logs are needed.
    local avg_latency=$(echo "$log_output" | grep latency | awk '{print $12}' | awk '{s+=$1} END {if (NR>0) printf "%.f\n", s/NR; else print "N/A"}')
    local avg_sent=$(echo "$log_output" | grep 'sdv_lm_source' | grep Sent | awk '{print $9}' | awk '{s+=$1} END {if (NR>0) printf "%.f\n", s/NR; else print "N/A"}')
    local avg_received=$(echo "$log_output" | grep 'sdv_lm_sink' | grep Received | awk '{print $9}' | awk '{s+=$1} END {if (NR>0) printf "%.f\n", s/NR; else print "N/A"}')
    local loss=$(echo "$log_output" | grep Total | tail -n 1 | awk '{print $19}')

    # Append results to Markdown file (Mode is now in the main file header)
    echo "| PubSub ($subscription_type) | $message_size_label | $instances | $freq_label | ${avg_sent:-N/A} | ${avg_received:-N/A} | ${avg_latency:-N/A} | ${loss:-N/A} |" >> "$OUTPUT_FILE"
}

# Callback to reset the frequency property for PubSub
reset_pubsub_frequency_prop_callback() {
    $ADB_CMD_SOURCE shell setprop persist.com.android.sdv.sample.stresstest.source.pub_frequency_hz 0
}

# Callback to set the frequency property for RPC
set_rpc_frequency_prop_callback() {
    local frequency="$1"
    $ADB_CMD_SINK shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_frequency_hz "$frequency"
}

# Callback to start services in the correct order for RPC
start_rpc_services_callback() {
    local source_service="$1"
    local sink_service="$2"
    local instances="$3"

    for (( i=1; i<=$instances; i++ )); do
      $ADB_CMD_SINK   shell setprop persist.com.android.sdv.sample.stresstest.source.instance_name instance"$i"
      # Start Source (server) first
      $ADB_CMD_SOURCE shell sdv_service_bundle start "$source_service""$i"
      sleep 1 # Give source a moment
      # Start Sink (client) second
      $ADB_CMD_SINK   shell sdv_service_bundle start "$sink_service""$i"
      sleep 3 # Give services a moment to fully start up and connect
    done
}

# Callback to collect metrics and format output for RPC
collect_rpc_metrics_callback() {
    local message_size_label="$1"
    local instances="$2"
    local freq_label="$3"
    local log_output="$4"
    # subscription_type parameter is not used for RPC metrics

    # RPC metrics are logged by the sink (client)
    local avg_latency=$(echo "$log_output" | grep "Average ${message_size_label} RPC latency" | awk '{print $14}' | awk '{s+=$1} END {if (NR>0) printf "%.f\n", s/NR; else print "N/A"}')
    local avg_reqs_per_sec=$(echo "$log_output" | grep "Made .* ${message_size_label} RPC requests" | awk '{print $9}' | awk '{s+=$1} END {if (NR>0) printf "%.f\n", s/NR; else print "N/A"}')

    # Append results to Markdown file (Mode is now in the main file header)
    # Note: Using avg_reqs_per_sec for both 'Sent' and 'Recv' columns for RPC as it represents calls made/completed.
    # The 'loss' column for RPC is N/A as per original script's table output for RPC.
    echo "| RPC | $message_size_label | $instances | $freq_label | ${avg_reqs_per_sec:-N/A} | ${avg_reqs_per_sec:-N/A} | ${avg_latency:-N/A} | N/A |" >> "$OUTPUT_FILE"
}

# Callback to reset the frequency property for RPC
reset_rpc_frequency_prop_callback() {
    $ADB_CMD_SINK shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_frequency_hz 0
}

# Callback to continuously restart services during a test (Simplified)
restart_services_continuously_callback() {
  local adb_cmd_source="$1"
  local adb_cmd_sink="$2"
  local source_service_base="$3" # e.g., local-vm:com.android.sdv.sample.stresstest.Source/instance
  local sink_service_base="$4"   # e.g., local-vm:com.android.sdv.sample.stresstest.Sink/instance
  local instances="$5"
  local loop_log_prefix="[$(date +"%Y-%m-%d %H:%M:%S") RestartLoop PID $!]"

  echo "$loop_log_prefix Starting continuous service restart. Instances: $instances."

  # This loop will be killed by the main script when the test duration is over.
  # Trap SIGTERM to allow for a cleaner exit message if needed, though the parent will SIGKILL if it doesn't exit.
  trap 'echo "$loop_log_prefix Terminating on signal."; exit 0' SIGTERM SIGINT

  while true; do
    loop_log_prefix="[$(date +"%Y-%m-%d %H:%M:%S") RestartLoop PID $!]"
    echo "$loop_log_prefix Stopping $instances pairs of service bundle instance(s)..."
    for (( j=1; j<=$instances; j++ )); do
      $adb_cmd_sink shell sdv_service_bundle stop "${sink_service_base}${j}" >/dev/null 2>&1 || echo "$loop_log_prefix WARN: Sink ${j} stop command failed."
      $adb_cmd_source shell sdv_service_bundle stop "${source_service_base}${j}" >/dev/null 2>&1 || echo "$loop_log_prefix WARN: Source ${j} stop command failed."
    done

    echo "$loop_log_prefix Waiting for 1 seconds after stop..."
    sleep 1

    echo "$loop_log_prefix Starting $instances pairs of service bundle instance(s)..."
    for (( j=1; j<=$instances; j++ )); do
      $adb_cmd_sink shell sdv_service_bundle start "${sink_service_base}${j}" >/dev/null 2>&1 || echo "$loop_log_prefix WARN: Sink ${j} start command failed."
      sleep 1 # Give sink a moment
      $adb_cmd_source shell sdv_service_bundle start "${source_service_base}${j}" >/dev/null 2>&1 || echo "$loop_log_prefix WARN: Source ${j} start command failed."
    done

    echo "$loop_log_prefix Services restarted. Sleeping for 3 seconds before next cycle."
    sleep 3 # Interval between restart cycles
  done
}

# Placeholder callback for tests that don't need a during-test action
no_during_test_action() {
    : # Do nothing
}

# --- Placeholder callbacks for log-only mode ---

logonly_frequency_prop_callback() {
  : # Do nothing
}
logonly_start_services_callback() {
  : # Do nothing
}
logonly_during_test_action() {
  : # Do nothing
}
logonly_collect_metrics_callback() {
    echo "| LogOnly | N/A | N/A | N/A | N/A | N/A | N/A | N/A |" >> "$OUTPUT_FILE"
}
logonly_reset_frequency_prop_callback() {
  : # Do nothing
}

# --- Execute stress tests ---

echo "Starting test sequence in $MODE mode..."
echo "Continuous logs will be saved to: $CONTINUOUS_LOG_DIR"
echo "WARNING: For very long tests, ensure this script and its background processes are not terminated (e.g., run via 'nohup ... &')."

if [ "$LOG_ONLY_MODE" = true ]; then
  echo "###############################################"
  echo "#             Log-Only Mode                 #"
  echo "###############################################"
  echo "Skipping PubSub and RPC tests. Running in log-only mode."
  run_test \
    "LogOnly" \
    "Log-Only Test Run" \
    "stresstest.placeholder" \
    "stresstest.placeholder" \
    "$TEST_DURATION" \
    "LogOnly" \
    "LogOnly" \
    "0" \
    "0" \
    logonly_frequency_prop_callback \
    logonly_start_services_callback \
    logonly_during_test_action \
    logonly_collect_metrics_callback \
    logonly_reset_frequency_prop_callback
  echo "Log-Only run finished."
  echo "Continuous logs (if any were generated) saved in: $CONTINUOUS_LOG_DIR"
  exit 0
fi

# Determine which during-test action callback to use based on ENABLE_RESTARTS flag
during_test_callback_to_use="no_during_test_action"
if [ "$ENABLE_RESTARTS" = true ]; then
  during_test_callback_to_use="restart_services_continuously_callback"
fi

# --- PubSub Tests ---
echo "###############################################"
echo "#             PubSub Test Suite               #"
echo "###############################################"
$ADB_CMD_SINK shell setprop persist.com.android.sdv.sample.stresstest.sink.use_subscriber false
for n in "${INSTANCES[@]}"; do
  for freq in "${PUBSUB_FREQUENCIES[@]}"; do
    freq_label="${freq}Hz"
    if [[ "$freq" == "0" ]]; then freq_label="Max"; fi

    # Run the "small" PubSub test scenario for the current frequency (Observer)
    run_test \
      "PubSub" \
      "Small Message PubSub @ ${freq_label} (Observer)" \
      "persist.com.android.sdv.sample.stresstest.source.pub_small" \
      "persist.com.android.sdv.sample.stresstest.sink.sub_small" \
      "$TEST_DURATION" \
      "small" \
      "Observer" \
      "$freq" \
      "$n" \
      set_pubsub_frequency_prop_callback \
      start_pubsub_services_callback \
      "$during_test_callback_to_use" \
      collect_pubsub_metrics_callback \
      reset_pubsub_frequency_prop_callback


    # Run the "large" PubSub test scenario for the current frequency (Observer)
    run_test \
      "PubSub" \
      "Large Message PubSub @ ${freq_label} (Observer)" \
      "persist.com.android.sdv.sample.stresstest.source.pub_large" \
      "persist.com.android.sdv.sample.stresstest.sink.sub_large" \
      "$TEST_DURATION" \
      "large" \
      "Observer" \
      "$freq" \
      "$n" \
      set_pubsub_frequency_prop_callback \
      start_pubsub_services_callback \
      "$during_test_callback_to_use" \
      collect_pubsub_metrics_callback \
      reset_pubsub_frequency_prop_callback
  done
done


$ADB_CMD_SINK shell setprop persist.com.android.sdv.sample.stresstest.sink.use_subscriber true
for n in "${INSTANCES[@]}"; do
  for freq in "${PUBSUB_FREQUENCIES[@]}"; do
    freq_label="${freq}Hz"
    if [[ "$freq" == "0" ]]; then freq_label="Max"; fi

    # Run the "small" PubSub test scenario for the current frequency (Subscriber)
    run_test \
      "PubSub" \
      "Small Message PubSub @ ${freq_label} (Subscriber)" \
      "persist.com.android.sdv.sample.stresstest.source.pub_small" \
      "persist.com.android.sdv.sample.stresstest.sink.sub_small" \
      "$TEST_DURATION" \
      "small" \
      "Subscriber" \
      "$freq" \
      "$n" \
      set_pubsub_frequency_prop_callback \
      start_pubsub_services_callback \
      "$during_test_callback_to_use" \
      collect_pubsub_metrics_callback \
      reset_pubsub_frequency_prop_callback

    # Run the "large" PubSub test scenario for the current frequency (Subscriber)
    run_test \
      "PubSub" \
      "Large Message PubSub @ ${freq_label} (Subscriber)" \
      "persist.com.android.sdv.sample.stresstest.source.pub_large" \
      "persist.com.android.sdv.sample.stresstest.sink.sub_large" \
      "$TEST_DURATION" \
      "large" \
      "Subscriber" \
      "$freq" \
      "$n" \
      set_pubsub_frequency_prop_callback \
      start_pubsub_services_callback \
      "$during_test_callback_to_use" \
      collect_pubsub_metrics_callback \
      reset_pubsub_frequency_prop_callback
  done
done

# --- RPC Tests ---
echo "###############################################"
echo "#               RPC Test Suite                #"
echo "###############################################"
for n in "${INSTANCES[@]}"; do
  for freq in "${RPC_FREQUENCIES[@]}"; do
    freq_label="${freq}Hz"
    if [[ "$freq" == "0" ]]; then freq_label="Max"; fi

    # Run the "small" RPC test scenario for the current frequency
    run_test \
      "RPC" \
      "Small Message RPC @ ${freq_label}" \
      "persist.com.android.sdv.sample.stresstest.source.rpc_small" \
      "persist.com.android.sdv.sample.stresstest.sink.rpc_small" \
      "$TEST_DURATION" \
      "small" \
      "" \
      "$freq" \
      "$n" \
      set_rpc_frequency_prop_callback \
      start_rpc_services_callback \
      "$during_test_callback_to_use" \
      collect_rpc_metrics_callback \
      reset_rpc_frequency_prop_callback

    # Run the "large" RPC test scenario for the current frequency
    run_test \
      "RPC" \
      "Large Message RPC @ ${freq_label}" \
      "persist.com.android.sdv.sample.stresstest.source.rpc_large" \
      "persist.com.android.sdv.sample.stresstest.sink.rpc_large" \
      "$TEST_DURATION" \
      "large" \
      "" \
      "$freq" \
      "$n" \
      set_rpc_frequency_prop_callback \
      start_rpc_services_callback \
      "$during_test_callback_to_use" \
      collect_rpc_metrics_callback \
      reset_rpc_frequency_prop_callback
  done
done

echo "All stress tests finished."
echo "Continuous logs (if any were generated) saved in: $CONTINUOUS_LOG_DIR"
echo "Summary results in: $OUTPUT_FILE"
if [ -f "$CRITICAL_ERROR_LOG_FILE" ]; then
    echo "A critical error occurred. Details in: $CRITICAL_ERROR_LOG_FILE"
fi

# Final cleanup if script exits normally
trap - EXIT SIGINT SIGTERM USR1
cleanup_background_collectors
echo "Script finished."
exit 0