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

# Performance Measurement Scenario 5

Single VM, using Middleware Pub/Sub as transport, two publishers, three
subscriptions. PerfFirst and PerfSecond both contain an observer (event-based).
PerfFirst additionally contains a subscriber (using polling).

```text
+-------+   +-------+   +-------+
|  Pub--|---| Comms |---|->Sub  |
|       |   | Stack |   |       |
|  Sub<-|-+-| Data  |---|--Pub  |
|       | | | Tunnel|   |       |
|  Sub<-|-+ |       |   |       |
+-------+   +-------+   +-------+
PerfFirst               PerfSecond
ServiceBundle           ServiceBundle
```

```text
    +-------------+                    +-------------+
    |  PerfFirst  |                    |  PerfSecond |
    +-------------+                    +-------------+
           |                                  |
every 1s   |                                  |
+--------------------------------------------------------+
|          |   RepNesTestMsg / SmallTestMsg   |          |
|          |--------------------------------->|          |
|          |                                  |          |
|          |   RepNesTestMsg / SmallTestMsg   |          |
|          |<---------------------------------|          |
+--------------------------------------------------------+
           |                                  |
           |                                  |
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
croot system/software_defined_vehicle/samples/vsidl/perf5/
vsidlc -c catalog/ -o . -d $ANDROID_BUILD_TOP/system/software_defined_vehicle/common/protos/com/android/sdv/test_messages -p
```

## Build

To build the project, run the following command:

```bash
m installclean && m
```

## Running service bundles

Start a VM

```bash
sdv-cf create --instance_name=instance1
```

Make sure that you have root privileges:

```bash
adb root
```

OPTIONAL - Configure the service bundles to exchange the SmallTestMessage
instead of the RepNesTestMessage.

```bash
adb shell setprop persist.com.android.sdv.sample.perf5.small_test_message true
```

Service bundles may be started on a device with the following commands:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf5.PerfFirst/instance
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf5.PerfSecond/instance
```

**NOTE:** The logic of service bundle does not implement the full lifecycle flow
currently. Meaning that `start`/`stop` commands would not properly resume the
execution flow.

## Observing the output

```bash
adb logcat *:F com_android_sdv_sample_perf5_PerfFirst_instance:* com_android_sdv_sample_perf5_PerfSecond_instance:*
```

## Getting perfetto traces

```bash
croot
external/perfetto/tools/record_android_trace --config system/software_defined_vehicle/samples/tracing/config/trace_cfg.pbtx
```
