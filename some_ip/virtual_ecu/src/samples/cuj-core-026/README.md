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

This sample is meant to demonstrate CUJ-CORE-026.

## Building the sample

```
m sdv_vsomeip_cuj_core_026
```

## Configuring the sample

This sample can be configured through environment variables to adjust the size of the published event and the publishing frequency.

- To adjust the frequency:

```
export CUJ26_PUB_INTERVAL_MS={publishing_interval_ms}
```
Default value is 3,000, max allowed value is 100,000

- To adjust the payload size:

```
export CUJ26_LOAD_SIZE={payload_size_bytes}
```
Default value is 300,000, max allowed value is 1,000,000

- To adjust the number of messages published at every interval:

```
export CUJ26_PUB_AMOUNT={amount_per_interval}
```
Default value is 1, max allowed value is 100

## Running the sample

* Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/cuj_core_026_someip.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_cuj_core_026"
```

## CUJ CORE 26 Service Description

A service that publishes a variable sized payload (adjusted via environment variables). It subscribes to a similarly defined payload, whose size is independent from the published payload.

|   ID   |  Instance  |  Type    | Port |
|:------:|:----------:|:--------:|:----:|
| 0x5100 | 0x1000     | Reliable | 5100 |

### Structs

  The `Cuj26EventData` struct is defined as:

  ```
  struct Cuj26EventData {
    std::string value;
    std::vector<uint8_t> load;
  }
  ```

### Events

* `Cuj26Event`

  Sent every `CUJ26_PUB_INTERVAL_MS` milliseconds. This event is meant to showcase publishing large SOME/IP event payloads to SDV .

  |   ID   | Type                | Group  |
  |:------:|:-------------------:|:------:|
  | 0x8510 | NOTIFICATION (0x02) | 0x9510 |

### Expected logs

When running this sample, before starting the SDV service bundle, you should expect to see the following logs:

```
[INFO] Publishing payload with size 300011.
```

After starting the corresponding SDV service bundle, the following logs should start to appear:
```
[INFO] CujCore26Service::onVsomeipMessage(): method=22
[INFO] [EVENT SUBSCRIBER] [CujCore26SdvPayload] Received payload with length 300011
```
