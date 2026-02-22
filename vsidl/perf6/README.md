<!--
  Copyright (C) 2026 The Android Open Source Project

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
-->

# Performance Measurement Scenario 6

Single VM, using Middleware Pub/Sub as transport, one publishers, three
subscriptions.

```
    PerfFirst +-------+
ServiceBundle |  Pub--|--+
    instance1 +-------+  |
                         |  +-------+     +-------+
    PerfFirst +-------+  |  | Comms |     |       | PerfSecond
ServiceBundle |  Pub--|--+--| Stack |-----|->Sub  | ServiceBundle
    instance2 +-------+  |  | DataT |     |       |
                         |  +-------+     +-------+
    PerfFirst +-------+  |
ServiceBundle |  Pub--|--+
    instance3 +-------+

```

## Folder structure

*   `apex/` - Everything related to the APEX package.
*   `catalog/` - A usual simple VSIDL catalog.
*   `config/` - Perfetto tracing configuration
*   `generated_rs/` - Generated middleware code.
*   `services/` - Implementation of service bundle libraries. One source file
    for each service bundle.

## Generating middleware

The following command could be used to generate a middleware for the sample:

```bash
croot system/software_defined_vehicle/samples/vsidl/perf6/
vsidlc -c catalog/ -o . -d $ANDROID_BUILD_TOP/system/software_defined_vehicle/common/protos/com/android/sdv/test_messages -p
```

## Build

To build the project, run the following command:

```bash
m
```

## Running service bundles

Start a VM

```bash
# Clear all Cuttlefish devices
cvd reset -y ; (yes | cvd rm) ; cvd clear
# Instantiate new Cuttlefish device
sdv-cf create --instance_name=instance1
export SERIAL=0.0.0.0:6520
```

Make sure that you have root privileges:

```bash
adb root
```

Service bundles may be started on a device with the following commands:

```bash
adb -s $SERIAL shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf6.PerfFirst/instance1
adb -s $SERIAL shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf6.PerfFirst/instance2
adb -s $SERIAL shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf6.PerfFirst/instance3
adb -s $SERIAL shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf6.PerfSecond/instance
```

**NOTE:** The logic of service bundle does not implement the full lifecycle flow
currently. Meaning that `start`/`stop` commands would not properly resume the
execution flow.

## Observing the output

```bash
adb -s $SERIAL logcat *:F com_android_sdv_sample_perf6_PerfFirst_instance1:* com_android_sdv_sample_perf6_PerfFirst_instance2:* com_android_sdv_sample_perf6_PerfFirst_instance3:* com_android_sdv_sample_perf6_PerfSecond_instance:*
```

## Getting perfetto traces

```bash
croot
external/perfetto/tools/record_android_trace --config system/software_defined_vehicle/samples/tracing/config/trace_cfg.pbtx
```
