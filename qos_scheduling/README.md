# QoS Scheduling Sample

This sample demonstrates the use of Quality of Service (QoS) scheduling profiles in a Software Defined Vehicle (SDV) environment. It measures the performance of a CPU-intensive task when executed under different scheduling profiles.

## Overview

The sample consists of three services:

1. **PerformanceTesterNormal**: Executes a scheduling performance test under a *normal* scheduling profile.
2. **PerformanceTesterElevated**: Executes a scheduling performance test under an *elevated* (higher priority) scheduling profile.
3. **PerformanceTester**: A client service that connects to both `PerformanceTesterNormal` and `PerformanceTesterElevated` and reports the results.

Each test runs with 10 threads for 10 seconds, calculating the "total scheduling performance test result" in arbitrary units.

## How to use

1. Set the orchestrator configuration path to the sample's orchestration config:

    ```bash
    adb root
    adb shell setprop persist.sdv.orchestrator_config_path /etc/orch/vm_qos_scheduling_orch_config.textproto
    ```

2. Reboot the device:

    ```bash
    adb reboot
    ```

3. Observe the logs:

    ```bash
    adb logcat | grep qos
    ```

## Example output

You should see logs indicating the start and result of each test, as well as a comparison:

```bash
sdv_sample_qos_common: Starting scheduling performance test with 10 threads for 10s
sdv_sample_qos_common: Total scheduling performance test result: 101139298 units
sdv_sample_qos_common: Total scheduling performance test result: 11494645 units
sdv_lm_performance_tester: Normal: 11.5M, Elevated: 101.1M (Elevated is 8.80x faster)
```
