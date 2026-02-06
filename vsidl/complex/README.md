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

# Complex message sample

## Introduction

This sample consists of two service bundles that exchange a
[`ComplexMessage`](catalog/complex_message.proto):

-   [`ComplexMessagePublisher`](service_bundles/complex_message_publisher)
-   [`ComplexMessageSubscriber`](service_bundles/complex_message_subscriber)

## Run the sample

To run the sample, first create two VMs:

```bash
sdv-cf create --instance_name=instance1
sdv-cf create --instance_name=instance2
```

After the VMs have started, start the service bundles:

```bash
adb -s 0.0.0.0:6520 root
adb -s 0.0.0.0:6520 shell sdv_service_bundle start local-vm:com.android.sdv.sample.complex.ComplexMessagePublisher/instance
adb -s 0.0.0.0:6521 root
adb -s 0.0.0.0:6521 shell sdv_service_bundle start local-vm:com.android.sdv.sample.complex.ComplexMessageSubscriber/instance
```

Finally, check the logs:

```bash
# Each matching log should be printed every 3 seconds
adb -s 0.0.0.0:6520 logcat *:F com_android_sdv_sample_complex_ComplexMessagePublisher_instance:V | grep 'Received RPC Request'
adb -s 0.0.0.0:6520 logcat *:F com_android_sdv_sample_complex_ComplexMessagePublisher_instance:V | grep 'Sent ComplexMessage'
adb -s 0.0.0.0:6521 logcat *:F com_android_sdv_sample_complex_ComplexMessageSubscriber_instance:V | grep 'RPC Request'
adb -s 0.0.0.0:6521 logcat *:F com_android_sdv_sample_complex_ComplexMessageSubscriber_instance:V | grep 'Subscribed message received'
```

The message contents can be reviewed in greater detail within the logs by
removing `| grep ...` from the above commands.
