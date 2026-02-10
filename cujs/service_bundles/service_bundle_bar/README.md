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

# Sample service bundle Bar

`ServiceBundleBar` is a sample service bundle demonstrating lifecycle
`ServiceBundle` trait implementation with the generated middleware from the
CUJ(s) VSIDL catalog.

## Behavior

`ServiceBundleBar` searches for the `FooRPC` RPC service. In case the search is
unsuccessful, `ServiceBundleBar` keeps repeatedly searching every second for 30
seconds. Once the connection is successful, `ServiceBundleBar` requests `foo`
rpc every 3 seconds. Request and response are logged.

`ServiceBundleBar` subscribes to the `FooMessage` messages and log them when
available.

## Setup and execution

### Auto / Orchestration

`ServiceBundleBar` is expected to be launched on the VM start. For more details,
please follow
[CUJ instruction](/system/software_defined_vehicle/samples/cujs/cuj-core-22/README.md).

### Setup RPC requests interval

RPC call interval in milliseconds can be set with the system property
`persist.com.android.sdv.sample.bar.rpc_interval_ms` :

```bash
adb shell setprop persist.com.android.sdv.sample.bar.rpc_interval_ms 10000
```

Note: The default interval is 3 seconds.

Warning: The minimal interval limit is 1ms.

Warning: The maximum interval limit is 100_000ms (100 seconds).

### Setup request load size

RPC request `load` size in bytes can set with the system property
`persist.com.android.sdv.sample.bar.load_size` :

```bash
adb shell setprop persist.com.android.sdv.sample.bar.load_size 5
```

Note: The default `load` size is 0 and the field is omitted.

Warning: The minimal `load` size is 1 byte.

Warning: The maximum `load` size is 1_000_000 bytes (1 MByte).

### Manual launch

`ServiceBundleBar` can be manually started by:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.bar.ServiceBundleBar/instance
```

### Gather bar logs

To gather logs use the logcat filtering:

```bash
adb logcat *:F sample_bar:V
```
