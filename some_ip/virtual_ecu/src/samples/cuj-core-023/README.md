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

This sample is meant to demonstrate CUJ-CORE-023.

## Building the sample

```
m sdv_vsomeip_cuj_core_023
```

## Running the sample

* Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/cuj_core_023_someip.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_cuj_core_023"
```

## CUJ CORE 23 Service Description

|   ID   |  Instance  |  Type    | Port |
|:------:|:----------:|:--------:|:----:|
| 0x5200 | 0x1000     | Reliable | 5200 |

The service publishes an event, and also subscribes to an event published by a SDV service. Both the published and subscribed events have the same payload definition.

The service acts a server for a method `DoubleNum` that accepts an integer as an argument and returns its value doubled. It also peridocially (every 1100 ms) calls a method `AddTen`.

### Structs

  The `Cuj23EventData` struct is defined as:

  ```
  struct Cuj23EventData {
    uint32_t value;
  }
  ```

### Offered Events

* `Cuj23Event`

  Sent every 1000 milliseconds.

  |   ID   | Type                | Group  |
  |:------:|:-------------------:|:------:|
  | 0x8520 | NOTIFICATION (0x02) | 0x9520 |

### Offered Methods

* `DoubleNum`

  |   ID   | Type           |
  |:------:|:--------------:|
  | 0x1500 | REQUEST (0x00) |

### Expected logs

When running this sample after starting the SDV service bundle, you should expect to see the following logs:

```
[INFO] [EVENT SUBSCRIBER] [CujCore23SdvPayload] Received payload with value 45
[INFO] [SOME/IP Request] [CujCore23SomeIpPayload] Received request to double num with value 21
[INFO] Publishing payload with value 23.
[INFO] Sending Request to Add Ten for value 321
[INFO] CujCore23Service::onVsomeipMessage(): method=1600
[INFO] [SOME/IP Response] [CujCore23SdvPayload] Received response to Add Ten with value 331
```
