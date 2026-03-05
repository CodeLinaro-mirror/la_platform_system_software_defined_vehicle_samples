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

# SDV CORE: Publication message loss

The sample based on [CUJ-8](../cuj-core-8/README.md) and not focused on
demonstrating any SDV features, but rather validating the messages loss in high
throughput Pub/Sub communication.

## Components

### VSIDL, Service Bundles, MW, packaging

Please, read the [CUJ-8 README](../cuj-core-8/README.md) to get familiar with
[CUJs VSIDL catalog](/system/software_defined_vehicle/samples/cujs/catalog),
service bundles `ServiceBundleFoo` and `ServiceBundleQux`.

### Orchestration

This sample does not require any orchestration configurations. The samples are
to be started manually.

### Gathering logs

To gather `ServiceBundleFoo` and `ServiceBundleQux` logs use the logcat
filtering:

```bash
adb logcat *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* sample_qux:*
```

## Setup and Execution

### Build

```bash
m installclean && m
```

### Reset previously created VMs

```bash
cvd reset -y ; (yes | cvd rm) ; cvd clear
```

### Create 2 VM instances

```bash
# Create 1st VM.
sdv-cf create --instance_name=instance1
# Create 2nd VM.
sdv-cf create --instance_name=instance2
# List devices to detect serials of each VM.
# Example of output:
#   List of devices attached
#   0.0.0.0:6520    device
#   0.0.0.0:6521    device
adb devices
# Set the SERIAL of the 1st VM
export SERIAL1=0.0.0.0:6520
# Set the SERIAL of the 2nd VM
export SERIAL2=0.0.0.0:6521
```

### Setup configurations for 1st VM (Foo)

To change publishing interval, load size and limit the amount of publishing
messages set the related system properties
`persist.com.android.sdv.sample.foo.pub_interval_ms`,
`persist.com.android.sdv.sample.foo.load_size` and
`persist.com.android.sdv.sample.foo.pub_maximum_amount`.

```bash
# Root device
adb -s $SERIAL1 root
# Enable debug and verbose logs
adb -s $SERIAL1 shell setprop persist.log.tag V
# Set publishing interval to 30 msec
adb -s $SERIAL1 shell setprop persist.com.android.sdv.sample.foo.pub_interval_ms 30
# Set publishing load size to 300 KBytes
adb -s $SERIAL1 shell setprop persist.com.android.sdv.sample.foo.load_size 300000
# Set publishing exactly 1000 Foo messages
adb -s $SERIAL1 shell setprop persist.com.android.sdv.sample.foo.pub_maximum_amount 1000
```

### Start ServiceBundleQux on the 2nd VM

Warning: we need to start `Qux` before `Foo` to guaranty that all 1000
`FooMessages`s can be received by `Qux`.

```bash
# Root device
adb -s $SERIAL2 root
# Enable debug and verbose logs
adb -s $SERIAL2 shell setprop persist.log.tag V
# Run Qux bundle
adb -s $SERIAL2 shell sdv_service_bundle start local-vm:com.android.sdv.sample.qux.ServiceBundleQux/instance
# Find service bundle in logcat
adb -s $SERIAL2 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.qux.*ServiceBundleQux.*is started' || echo 'Bundle NOT FOUND'
```

### Start ServiceBundleFoo on the 1st VM

```bash
# Root device
adb -s $SERIAL1 root
# Run Foo bundle
adb -s $SERIAL1 shell sdv_service_bundle start local-vm:com.android.sdv.sample.foo.ServiceBundleFoo/instance
# Find service bundle in logcat
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.foo.*ServiceBundleFoo.* is started' || echo 'Bundle NOT FOUND'
```

### Check 1000 FooMessages sent

Check `ServiceBundleFoo` sent the FooMessage:

```bash
adb -s $SERIAL1 logcat -d *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* sample_qux:*  | grep "Sent.*FooMessage.*42\|Sent.*1000 from 1000"
```

### Check 1000 FooMessages received

Warning: We expect all 1000 messages to be received, but 999 is also enough for
validation.

```bash
adb -s $SERIAL2 logcat -d *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* com_android_sdv_sample_qux_ServiceBundleQux_instance:*  | grep "Received.*FooMessage" | grep "999\|1000"
```
