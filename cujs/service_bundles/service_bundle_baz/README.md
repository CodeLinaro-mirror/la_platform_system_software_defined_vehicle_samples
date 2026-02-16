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

# Sample service bundle Baz

`ServiceBundleBaz` is a sample service bundle demonstrating lifecycle
`ServiceBundle` trait implementation with the generated middleware from the
CUJ(s) VSIDL catalog.

## Behavior

`ServiceBundleBaz` subscribes to the `FooMessage` messages and poll them every
10 ms.

`ServiceBundleBaz` searches for the `FooRPC` RPC service and requests `foo` rpc
every 3 seconds. Request and response are logged.

## Setup and execution

### Auto / Orchestration

`ServiceBundleBaz` is expected to be launched on the VM start. For more details,
please follow
[CUJ instruction](/system/software_defined_vehicle/samples/cujs/cuj-core-8/README.md).

### Setup RPC requests interval

RPC call interval in milliseconds can be set with the system property
`persist.com.android.sdv.sample.baz.rpc_interval_ms` :

```bash
adb shell setprop persist.com.android.sdv.sample.baz.rpc_interval_ms 15000
```

Note: The default interval is 3 seconds.

Warning: The minimal interval limit is 1ms.

Warning: The maximum interval limit is 100_000ms (100 seconds).

### Setup request load size

RPC request `load` size in bytes can set with the system property
`persist.com.android.sdv.sample.baz.load_size` :

```bash
adb shell setprop persist.com.android.sdv.sample.baz.load_size 7
```

Note: The default `load` size is 0 and the field is omitted.

Warning: The minimal `load` size is 1 byte.

Warning: The maximum `load` size is 1_000_000 bytes (1 MByte).

### Setup polling subscription interval

Polling subscription interval in milliseconds can be set with the system property
`persist.com.android.sdv.sample.baz.sub_interval_ms` :

```bash
adb shell setprop persist.com.android.sdv.sample.baz.sub_interval_ms 200
```

Note: The default interval is 1 second.

Warning: The minimal interval limit is 1ms.

Warning: The maximum interval limit is 100_000ms (100 seconds).

### Manual launch

`ServiceBundleBaz` can be manually started by:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.baz.ServiceBundleBaz/instance
```

### Gather baz logs

To gather logs use the logcat filtering:

```bash
adb logcat *:F sample_baz:V
```
