<!-- Copyright (C) 2026 The Android Open Source Project

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License. -->

# Sample service based on vsomeip

This sample is meant to be used for SOME/IP Pub/Sub benchmarks. The sample can be used in 2 modes, "inflow" and "outflow". In "outflow" mode, the sample can be configured to
publish a payload a certain number of times at a frequency. The sample is configured via an RPC to start this mode.  The RPC takes the following arguments:

- The interval in ms between each message.
- The number of bursts to publish. A value of "0" is used to indicate an infinite number of messages.
- The number of messageto publish per burst. Can take on a minimum value of of "1".
- The payload to be published

The "inflow" mode is not yet implemented.

## Building the sample

```
m sdv_vsomeip_pubsub_benchmark
```

## Configuring the sample

This sample can be configured through a SOME/IP RPC. The sample is set to run with SOME/IP service ID 0x6100 and instance ID 0x1000. The outflow mode can be started via RPC to
method ID "5000", the inflow mode can be started via RPC to method ID "6000" and any test can be stopped via RPC to method ID "7000".


## Running the sample

* Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/pubsub_benchmark.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_pubsub_benchmark"
```

NOTE: You have to run this command once before starting an SOME/IP service on the host `sudo ip route add 224.0.0.0/4 dev cvd-ebr scope link`

* Device:

```sh
VSOMEIP_CONFIGURATION=/vendor/etc/vsomeip/pubsub_benchmark.json VSOMEIP_BASE_PATH=/data/vendor/vsomeip/ vendor/bin/sdv_vsomeip_pubsub_benchmark
```

### Events

* `OutflowEvent`

  |   ID   | Type                | Group  |
  |:------:|:-------------------:|:------:|
  | 0x8610 | NOTIFICATION (0x02) | 0x9610 |

### Methods

* `StartOutflowTest` - ID: "5000"

* `StartInflowTest` - ID: "6000"

* `Stop` - ID: 7000
