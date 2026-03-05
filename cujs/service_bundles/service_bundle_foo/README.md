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

# Sample service bundle Foo

`ServiceBundleFoo` is a sample service bundle demonstrating SDV lifecycle
`ServiceBundle` trait implementation with the generated middleware from the
CUJ(s) VSIDL catalog.

## Behavior

`ServiceBundleFoo` publishes several `FooMessage` messages with the interval.

`ServiceBundleFoo` implements `FooRPC` RPC service, which responses to `foo` rpc
request with the value and load from `GetFooRequest`.

`ServiceBundleFoo` subscribes to the `QuxMessage` messages and logs the amount
of received messages per bundle lifetime.

## Setup and execution

### Auto / Orchestration

`ServiceBundleFoo` is expected to be launched on the VM start. For more details,
please follow
[CUJ instruction](/system/software_defined_vehicle/samples/cujs/cuj-core-22/README.md).

### Setup RPC responses

RPC responses can be set with the system property
`persist.com.android.sdv.sample.foo.rpc_response` :

```bash
adb shell setprop persist.com.android.sdv.sample.foo.rpc_response 5
```

Note: The default responses is the request value, when the property is empty.

Warning: The minimal payload is 0.

Warning: The maximum value is u32::MAX (4_294_967_295).

### Setup publishing interval

Publishing interval in milliseconds can be set with the system property
`persist.com.android.sdv.sample.foo.pub_interval_ms` :

```bash
adb shell setprop persist.com.android.sdv.sample.foo.pub_interval_ms 5000
```

Note: The default interval is 3 second.

Warning: The minimal interval limit is 1ms.

Warning: The maximum interval limit is 100_000ms (100 seconds).

### Setup publishing amount per interval

Amount of publication per interval can be set with the system property
`persist.com.android.sdv.sample.foo.pub_amount` :

```bash
adb shell setprop persist.com.android.sdv.sample.foo.pub_amount 2
```

Note: The default amount of publication per interval is 1.

Warning: The minimal amount is 1.

Warning: The maximum amount 2000 times.

### Setup maximum publishing amount per execution

Amount of publication per service bundle execution can be set with the system
property `persist.com.android.sdv.sample.foo.pub_maximum_amount` :

```bash
adb shell setprop persist.com.android.sdv.sample.foo.pub_maximum_amount 100
```

Note: The default amount is 0, which means unlimited.

Warning: The minimal amount is 1.

Warning: The maximum amount 1_000_000 times. but 0 can be used as marker of
unlimited amount.

### Setup publishing load size

Publication `load` size in bytes can set with the system property
`persist.com.android.sdv.sample.foo.load_size` :

```bash
adb shell setprop persist.com.android.sdv.sample.foo.load_size 10
```

Note: The default `load` size is 0 and the field is omitted.

Warning: The minimal `load` size is 1 byte.

Warning: The maximum `load` size is 1_000_000 bytes (1 MByte).

### Setup publishing message value

Value of publication load can be set with the system property
`persist.com.android.sdv.sample.foo.pub_message_value` :

```bash
adb shell persist.com.android.sdv.sample.foo.pub_message_value 5
```

Note: The default value is 42.

Warning: The minimal value is 0.

Warning: The maximum value is u32::MAX (4_294_967_295).

### Setup publishing load content

Content of publication can be set with the system property
`persist.com.android.sdv.sample.foo.payload_filling_value` :

```bash
adb shell setprop persist.com.android.sdv.sample.foo.payload_filling_value 5
```

Note: The default payload is 42.

Warning: The minimal payload is 0.

Warning: The maximum payload is u8::MAX (255).

### Manual launch

`ServiceBundleFoo` can be manually started by:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.foo.ServiceBundleFoo/instance
```

### Gather foo logs

To gather logs use the logcat filtering:

```bash
adb logcat *:F sample_foo:V
```
