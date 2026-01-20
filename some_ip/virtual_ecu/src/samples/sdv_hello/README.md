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
m sdv_vsomeip_sdv_hello_client_sample
```

## Running the sample

* Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/sdv_hello_sample.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_sdv_hello_client_sample"
```

## SDV Hello Client Description

A client that calls a single method `say_hello` on an SDV service. The SDV service prepends the text "SDV Hello" to any string that is received.

### Structs

  The `HelloMessageRequest` struct is defined as:

  ```
  struct HelloMessageRequest {
    string request;
  }
  ```
