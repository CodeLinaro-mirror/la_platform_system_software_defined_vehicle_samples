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

# ComplexMessagePublisher service bundle

`ComplexMessagePublisher` is a sample service bundle that demonstrates
exchanging a complex message with it's companion service bundle,
`ComplexMessageSubscriber`.

## Behavior

`ComplexMessagePublisher` publishes one `ComplexMessage` every 3 seconds.

`ComplexMessagePublisher` implements `ComplexMessageRPC` RPC service, which
responses to `GetComplexMessage` rpc requests with the `message` from the
`GetComplexMessageRequest`. The `message.value` integer will be incremented by 1
in the response.

## Manual launch

`ComplexMessagePublisher` must be manually started by:

```bash
adb root
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.complex.ComplexMessagePublisher/instance
```

### Gather logs

To gather logs use the logcat filtering:

```bash
adb logcat *:F com_android_sdv_sample_complex_ComplexMessagePublisher_instance:V
```
