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

# ComplexMessageSubscriber service bundle

`ComplexMessageSubscriber` is a sample service bundle that demonstrates
exchanging a complex message with it's companion service bundle,
`ComplexMessagePublisher`.

## Behavior

`ComplexMessageSubscriber` searches for the `ComplexMessageRPC` RPC service. In
case the search is unsuccessful, `ComplexMessageSubscriber` keeps repeatedly
searching every second for 30 seconds. Once the connection is successful,
`ComplexMessageSubscriber` makes a request to the `GetComplexMessage` RPC
interface every 3 seconds. Requests and responses are logged.

`ComplexMessageSubscriber` subscribes to `ComplexMessage` messages and logs them
when they are received.

## Manual launch

`ComplexMessageSubscriber` must be manually started by:

```bash
adb root
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.complex.ComplexMessageSubscriber/instance
```

### Gather logs

To gather logs use the logcat filtering:

```bash
adb logcat *:F com_android_sdv_sample_complex_ComplexMessageSubscriber_instance:V
```
