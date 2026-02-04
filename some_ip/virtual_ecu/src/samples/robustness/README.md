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

## Building the sample

```
m sdv_vsomeip_robustness_tester
```

## Configuring the sample

This sample can be configured through an environemt variable to control its behavior (Publishing vs doing RPCs).

- To set this:

```
export ROB_CUJ_NUM={rob_cuj_num}
```
where rob_cuj_num can be 30, 31, or 33

## Running the sample

* Host (within the AOSP build environment):

```sh
ROB_CUJ_NUM=x VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/robustness_tester.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_robustness_tester"
```

* Device:

```sh
ROB_CUJ_NUM=x VSOMEIP_CONFIGURATION=/vendor/etc/vsomeip/robustness_tester.json VSOMEIP_BASE_PATH=/data/vendor/vsomeip/ vendor/bin/sdv_vsomeip_robustness_tester
```
## Service Description

A service that may be configured to either:

- publish an event with a single uint32 value. The event publishes values from 0 to 1000.

- perform RPC requests to another service


|   ID   |  Instance  |  Type    | Port |
|:------:|:----------:|:--------:|:----:|
| 0x7100 | 0x1000     | Reliable | 7100 |

- Publishing mode: The service publishes 1000 events and does no assertions

- RPC mode: The service waits until the RPC server becomes available and sends a request, before asserting on the received response in the `onVsomeipMessage` callback. The service expects that the RPC server will be toggled on/off 100 times. After the server is turned off for the 100th time, the test asserts that all its RPC requests were answered correctly and at least 100 requests were made.

### Events

* `void counterEvent(uint32_t: counter)`

  Sent every second with an incrementing value from 0 to 1000.

  |   ID   | Type                | Period  | Group  |
  |:------:|:-------------------:|:-------:|:------:|
  | 0x8710 | NOTIFICATION (0x02) | 1 sec.  | 0x9710 |