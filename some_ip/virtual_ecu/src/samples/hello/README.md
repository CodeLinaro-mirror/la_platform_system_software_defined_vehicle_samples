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
m sdv_vsomeip_hello_service_sample
```

## Running the sample

* Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/hello_service_sample.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_hello_service_sample"
```

## Hello Service Description

A service that offers a single method `say_hello` that prepends the word "Hello" to any string that is received.

|   ID   |  Instance  |  Type    | Port |
|:------:|:----------:|:--------:|:----:|
| 0x4200 | 0x1000     | Reliable | 4200 |

### Structs

  The `HelloMessageRequest` struct is defined as:

  ```
  struct HelloMessageRequest {
    string request;
  }
  ```

### Methods

* `String say_hello(HelloMessageRequest: request)`

  Receives a `String` parameter contained within the request, prepends the text "Hello" to it and sends the resulting string back a response. This method is meant to demonstrate translation of SDV RPC to SOME/IP Request/Response.
  ```
