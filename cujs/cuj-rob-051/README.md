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

# SDV ROBUSTNESS: Critical User Journey 051

The sample demonstrates two service bundles `Foo` (publisher), `Bar` (observer)
on two VM instances. When `Foo` is killed and started again, `Bar` re-creates
the observer based on availability of `Foo`.

## Components

Please, read the [CUJ-8 README](../cuj-core-8/README.md) to get familiar the
sample service bundles `ServiceBundleFoo`, `ServiceBundleBar`, and
`ServiceBundleBaz`, as well as SDV infrastructure and components.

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
cvd create --report_anonymous_usage_stats=y --config=sdv_core_instance1
# Create 2nd VM.
cvd create --report_anonymous_usage_stats=y --config=sdv_core_instance2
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

### Root and configure both devices

Root access is required to issue LCM commands.

```bash
# Enable debug and verbose logs
adb -s $SERIAL1 shell setprop persist.log.tag V
# Root device 1
adb -s $SERIAL1 root
# Enable debug and verbose logs
adb -s $SERIAL2 shell setprop persist.log.tag V
# Root device 2
adb -s $SERIAL2 root
```

### Start Foo and Bar

```bash
# Set the publishing interval for Foo to 200ms
adb -s $SERIAL1 shell setprop persist.com.android.sdv.sample.foo.pub_interval_ms 200
# Start Foo on VM1
adb -s $SERIAL1 shell sdv_service_bundle start local-vm:com.android.sdv.sample.foo.ServiceBundleFoo/instance
# Start Bar on VM2
adb -s $SERIAL2 shell sdv_service_bundle start local-vm:com.android.sdv.sample.bar.ServiceBundleBar/instance
```

### Verify Service Bundles are started

```bash
# Find service bundle in logcat
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.foo.*ServiceBundleFoo.*is started' || echo 'Bundle NOT FOUND'
# Find service bundle in logcat
adb -s $SERIAL2 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.bar.*ServiceBundleBar.*is started' || echo 'Bundle NOT FOUND'
```

### Check Publishing

In a new terminal window, check `ServiceBundleFoo` sent the FooMessage. Keep
alive:

```bash
adb -s $SERIAL1 logcat *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* | grep "Sent.*FooMessage.*42"
```

### Check Observation

In a new terminal window, check `ServiceBundleBar` received the FooMessage. Keep
alive:

```bash
adb -s $SERIAL2 logcat *:F com_android_sdv_sample_bar_ServiceBundleBar_instance:*  | grep "Received.*FooMessage.*42"
```

### Kill `Foo`

```bash
# Kill Foo
adb -s $SERIAL1 shell sdv_service_bundle destroy local-vm:com.android.sdv.sample.foo.ServiceBundleFoo/instance
```

### Verify ServiceBundleFoo is destroyed on the 1st VM

```bash
# Find service bundle in logcat
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.foo.*ServiceBundleFoo.*is destroyed' || echo 'Bundle NOT FOUND'
# Clear logcat
adb -s $SERIAL1 logcat -c
```

Check that no messages are published or received in the terminal windows
displaying pub/sub logs.

### Start Foo again

```bash
# Start Foo
adb -s $SERIAL1 shell sdv_service_bundle start local-vm:com.android.sdv.sample.foo.ServiceBundleFoo/instance
```

### Verify ServiceBundleFoo is started again on the 1st VM

```bash
# Find service bundle in logcat
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.foo.*ServiceBundleFoo.*is started' || echo 'Bundle NOT FOUND'
```

Check that messages are published and received in the terminal windows
displaying pub/sub logs.
