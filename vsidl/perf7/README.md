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

# Performance Measurement Scenario 7

Single VM, using Middleware Pub/Sub as transport, one publishers, three
subscriptions.

```text
                          +-------+ PerfBundle
                       +--|->Sub  | ServiceBundle
                       |  +-------+ subscriber1
+-------+   +-------+  |
|       |   | Comms |  |  +-------+ PerfBundle
|  Pub--|---| Stack |--+--|->Sub  | ServiceBundle
|       |   | DataT |  |  +-------+ subscriber2
+-------+   +-------+  |
PerfBundle             |  +-------+ PerfBundle
ServiceBundle          +--|->Sub  | ServiceBundle
publisher                 +-------+ subscriber3
```

Every second the publisher sends a message which is received by all three
subscribers.

```text
    +-------------+      +--------------+
    |  PerfFirst  |      |  PerfSecond  |
    +-------------+      +--------------+
           |             | i1 | i2 | i3 |
           |             +--------------+
           |                |    |   |
every 1s   |                |    |   |
+------------------------------------------+
|          | RepNesTestMsg  |    |   |     |
|          |--------------->|--->|-->|     |
|          |                |    |   |     |
+------------------------------------------+
           |                |    |   |
           |                |    |   |
```

## Generating middleware

The following command could be used to generate a middleware for the sample:

```bash
croot system/software_defined_vehicle/samples/vsidl/perf5/
vsidlc -c catalog/ -o . -d $ANDROID_BUILD_TOP/system/software_defined_vehicle/common/protos/com/android/sdv/test_messages -p
```

## Build

To build the project, run the following command:

```bash
m
```

## Setting up and configuring the VM

Start a VM

```bash
# Clear all Cuttlefish devices
cvd reset -y ; (yes | cvd rm) ; cvd clear
# Instantiate new Cuttlefish device
sdv-cf create --instance_name=instance1
```

Make sure that you have root privileges:

```bash
adb root
```

Configure the service bundles from Perf5 to not use the subscriber of
`PerfFirst` and not use the publisher of `PerfSecond`.

```bash
adb shell setprop persist.com.android.sdv.sample.perf5.perf_first.disable_sub true
adb shell setprop persist.com.android.sdv.sample.perf5.perf_second.disable_pub true
```

## Running service bundles

Service bundles may be started on a device with the following commands:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf5.PerfFirst/publisher
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf5.PerfSecond/subscriber1
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf5.PerfSecond/subscriber2
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.perf5.PerfSecond/subscriber3
```

**NOTE:** The logic of service bundle does not implement the full lifecycle flow
currently. Meaning that `start`/`stop` commands would not properly resume the
execution flow.

## Observing the output

```bash
adb logcat *:F com_android_sdv_sample_perf5_PerfFirst_publisher:* com_android_sdv_sample_perf5_PerfSecond_subscriber1:* com_android_sdv_sample_perf5_PerfSecond_subscriber2:* com_android_sdv_sample_perf5_PerfSecond_subscriber3:*
```

## Getting perfetto traces

```bash
croot
external/perfetto/tools/record_android_trace --config system/software_defined_vehicle/samples/tracing/config/trace_cfg.pbtx
```
