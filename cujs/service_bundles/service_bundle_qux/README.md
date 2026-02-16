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

# Sample service bundle Qux

`ServiceBundleQux` is a sample service bundle demonstrating SDV lifecycle
`ServiceBundle` trait implementation with the generated middleware from the
CUJ(s) VSIDL catalog.

## Behavior

`ServiceBundleQux` publishes `QuxMessage` messages with the interval.

`ServiceBundleQux` subscribes to the `FooMessage` messages and logs the amount
of received messages per bundle lifetime.

## Setup and execution

### Setup publishing interval

Publishing interval in milliseconds can be set with the system property
`persist.com.android.sdv.sample.qux.pub_interval_ms` :

```bash
adb shell setprop persist.com.android.sdv.sample.qux.pub_interval_ms 30
```

Note: The default interval is 3 second.

Warning: The minimal interval limit is 1ms.

Warning: The maximum interval limit is 100_000ms (100 seconds).

### Setup publishing load size

Publication `load` size in bytes can set with the system property
`persist.com.android.sdv.sample.qux.load_size` :

```bash
adb shell setprop persist.com.android.sdv.sample.qux.load_size 10
```

Note: The default `load` size is 0 and the field is omitted.

Warning: The minimal `load` size is 1 byte.

Warning: The maximum `load` size is 1_000_000 bytes (1 MByte).

### Manual launch

`ServiceBundleQux` can be manually started by:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.qux.ServiceBundleQux/instance
```

### Gather qux logs

To gather logs use the logcat filtering:

```bash
adb logcat *:F sample_qux:V
```
