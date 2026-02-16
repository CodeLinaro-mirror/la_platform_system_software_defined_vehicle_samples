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

# Stress Test Scenario

Individually activatable publishers and clients for stress testing throughput,
message loss, and resource consumption. Exchanged messages can be either small
(single uint32) or large (approx. 4MB).

```text
+-------+  SmallMsg  +-------+   +-------+
|  Pub--|------------| Comms |---|->Sub  |
|       |            | Stack |   |       |
|       |  LargeMsg  | Data  |   |       |
|  Pub--|------------| Tunnel|---|->Sub  |
|       |            +-------+   |       |
|       |                        |       |
| Serv<-|----SmallMessageRPC-----|->Clnt |
|       |                        |       |
|       |                        |       |
| Serv<-|----LargeMessageRPC-----|->Clnt |
|       |                        |       |
+-------+                        +-------+
Source                           Sink
ServiceBundle                    ServiceBundle
```

Depending on the activated properties, different messages will be published:

```text
    +--------------+      +--------------+
    |    Source    |      |     Sink     |
    +--------------+      +--------------+
            |                    |
loop        |                    |
[pub_small] |                    |
+------------------------------------------+
|           |   SmallMessage     |         |
|           |------------------->|         |
|           |                    |         |
+------------------------------------------+
            |                    |
            |                    |
loop        |                    |
[pub_large] |                    |
+------------------------------------------+
|           |   LargeMessage     |         |
|           |------------------->|         |
|           |                    |         |
+------------------------------------------+
            |                    |
            |                    |
```

## WORK IN PROGRESS

*   Instructions for setting up load (cpueater and memeater)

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
croot system/software_defined_vehicle/samples/vsidl/stresstest/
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

Select the scenario you want to test:

```bash
# PubSub with small requests / responses
adb shell setprop persist.com.android.sdv.sample.stresstest.source.pub_small true
adb shell setprop persist.com.android.sdv.sample.stresstest.sink.sub_small true
# PubSub with large requests / responses
adb shell setprop persist.com.android.sdv.sample.stresstest.source.pub_large true
adb shell setprop persist.com.android.sdv.sample.stresstest.sink.sub_large true
# RPC with small requests / responses
adb shell setprop persist.com.android.sdv.sample.stresstest.source.rpc_small true
adb shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_small true
# RPC with large requests / responses
adb shell setprop persist.com.android.sdv.sample.stresstest.source.rpc_large true
adb shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_large true
```

Configure at what frequency messages shall be published:

```bash
adb shell setprop persist.com.android.sdv.sample.stresstest.source.pub_frequency_hz 1000
```

Configure at what frequency RPC calls shall be made:

```bash
adb shell setprop persist.com.android.sdv.sample.stresstest.sink.rpc_frequency_hz 100
```

Configure using subscribers (polling) instead of observers (event-based):

```bash
adb shell setprop persist.com.android.sdv.sample.stresstest.sink.use_subscriber true
```

Service bundles may be started on a device with the following commands:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.stresstest.Sink/instance
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.stresstest.Source/instance
```

**NOTE:** The logic of service bundle does not implement the full lifecycle flow
currently. Meaning that `start`/`stop` commands would not properly resume the
execution flow.

## Start second instance

Before running Sink ServiceBundle, define which instance name this ServiceBundle
should look for. (i.e. 'instancea')

```bash
adb shell setprop persist.com.android.sdv.sample.stresstest.source.instance_name instancea
```

Start Sink and Source with the given service bundle (i.e. 'instancea').

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.stresstest.Sink/instancea
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.stresstest.Source/instancea
```

**NOTE:** the Sink instance name does not matter, but to make it easier is good
to use the same name.

## Getting performance stats

```bash
adb logcat *:F com_android_sdv_sample_stresstest_Sink_instance:I com_android_sdv_sample_stresstest_Source_instance:I com_android_sdv_sample_stresstest_Sink_instancea:I com_android_sdv_sample_stresstest_Source_instancea:I
```

This will print stats like this:

```text
03-26 17:20:42.513   765   770 I sdv_lm_source: Sent 32367 small messages in the last second
03-26 17:20:43.513   765   770 I sdv_lm_source: Sent 28799 small messages in the last second
03-26 17:20:44.513   765   770 I sdv_lm_source: Sent 26817 small messages in the last second
03-26 17:20:48.514   765   770 I sdv_lm_source: Sent 27302 small messages in the last second
```

## Getting CPU and Memory consumption

```bash
SOURCE_PID=$(adb shell "ps -A | grep 'Source:instance' | grep -v grep" | awk '{print $2}')
echo "Found Source PID: $SOURCE_PID"
SINK_PID=$(adb shell "ps -A | grep 'Sink:instance' | grep -v grep" | awk '{print $2}')
echo "Found Sink PID: $SINK_PID"

echo Overall CPU usage: $(adb shell grep 'cpu ' /proc/stat | awk '{usage=($2+$4)*100/($2+$4+$5)} END {print usage "%"}')
echo Overall memory usage: $(adb shell "top -bn1 | head -n 2 | tail -n 1" | awk '{print $4}')
echo Source CPU usage: $(adb shell "top -p "$SOURCE_PID" -bn 1 -o %CPU | tail -n 1")
echo Sink CPU usage: $(adb shell "top -p "$SINK_PID" -bn 1 -o %CPU | tail -n 1")
echo Source memory usage: $(adb shell "top -p "$SOURCE_PID" -bn 1 -o RES | tail -n 1")
echo Sink memory usage: $(adb shell "top -p "$SINK_PID" -bn 1 -o RES | tail -n 1")
```

## Getting perfetto traces

```bash
croot
external/perfetto/tools/record_android_trace --config system/software_defined_vehicle/samples/tracing/config/trace_cfg.pbtx
```
