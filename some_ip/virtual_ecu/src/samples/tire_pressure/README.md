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
m sdv_vsomeip_tire_pressure_sample
```

## Running the sample

* Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/tire_pressure_sample.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_tire_pressure_sample"
```

## Tire Pressure Service Description

A service that publishes 2 types of tire pressure values. It subscribes to 2 tire pressure values as well and offers a F&F method that can be triggered by other services to notify it of a tire pressure value.

|   ID   |  Instance  |  Type    | Port |
|:------:|:----------:|:--------:|:----:|
| 0x4100 | 0x1000     | Reliable | 4100 |

### Structs

  The `TirePressure` struct is defined as:

  ```
  struct TirePressure {
    uint32 pressure;
  }
  ```

  The `CompositeTirePressure` struct is defined as:

  ```
  struct CompositeTirePressure {
    uint32 outerPressure;
    TirePressure innerPressure;
  }
  ```

### Methods

* `void fireAndForgetSub(TirePressure: tirePressure)`

  Notifies the `TirePressureService` about an update in tire pressure via a fire and forget method. This method is meant to demonstrate translation of SDV topics to SOME/IP F&F methods.
  ```

### Events

* `void tirePressureEvent(TirePressure: tirePressure)`

  Sent every 3 seconds. This event is meant to demonstrate basic SOME/IP event to SDV topic translation.

  |   ID   | Type                | Period  | Group  |
  |:------:|:-------------------:|:-------:|:------:|
  | 0x8410 | NOTIFICATION (0x02) | 3 sec.  | 0x9410 |

* `void compositeTirePressureEvent(CompositeTirePressure: tirePressure)`

  Sent every 3 seconds. This event is meant to demonstrate SOME/IP event to SDV topic translation with nested structures.

  |   ID   | Type                | Period  | Group  |
  |:------:|:-------------------:|:-------:|:------:|
  | 0x8411 | NOTIFICATION (0x02) | 4 sec.  | 0x9411 |
