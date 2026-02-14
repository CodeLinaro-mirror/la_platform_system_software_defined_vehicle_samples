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

# SDV CORE: Critical User Journey 8

The sample demonstrates 3 service bundles `Foo`, `Bar` and `Baz` with VSIDL, MW,
Lifecycle, FQIN, UnitType, APEX deployment, cross VM Pub/Sub and RPC.

## Components

### VSIDL

`ServiceBundleFoo`, `ServiceBundleBar` and `ServiceBundleBaz` service bundles
are defined in the CUJs VSIDL catalog.

#### Pub/Sub

`ServiceBundleFoo` publishes every several seconds the `FooMessage` message.

`ServiceBundleBaz` subscribes every few seconds to the `FooMessage` messages and
logs if there was a message or nothing new was available.

`ServiceBundleBar` observes the `FooMessage` messages and logs them when
available.

#### RPC

`ServiceBundleFoo`, `ServiceBundleBar` and `ServiceBundleBaz` also RPC server
and client interface. This is maybe not relevant for this CUJs, but RPC is used
in other CUJs.

### Middleware (MW)

`ServiceBundleFoo`, `ServiceBundleBar` and `ServiceBundleBaz` service bundles
are generated with the `vsidl` compiler:

```bash
croot system/software_defined_vehicle/samples/cujs

vsidlc --catalog-path ./catalog/ --output-path ./
```

### Service Bundles and packages

`ServiceBundleFoo` is service bundle packed in apex `com.android.sdv.sample.foo`
in /product.

`ServiceBundleBar` is service bundle packed in apex `com.android.sdv.sample.bar`
in /product.

`ServiceBundleBaz` is service bundle packed in apex `com.android.sdv.sample.baz`
in /product.

### Lifecycle management

`ServiceBundleFoo`, `ServiceBundleBar` and `ServiceBundleBaz` implement the
service bundle trait to react on the create, start, stop and destroy events.

### Orchestration

Orchestration provides
[a set of configuration files](../configs/orchestration/README.md).

The following configuration files are explicitly used for this CUJ:

*   `vm_bar_orch_config.textproto` global configuration to automatically start
    `ServiceBundleBar` on startup,
*   `vm_foo_baz_orch_config.textproto` global configuration to automatically
    start `ServiceBundleFoo` and `ServiceBundleBaz` on startup.

### Gathering logs

To gather `ServiceBundleFoo`, `ServiceBundleBar` and `ServiceBundleBaz` logs use
the logcat filtering:

```bash
adb logcat *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* com_android_sdv_sample_bar_ServiceBundleBar_instance:* com_android_sdv_sample_baz_ServiceBundleBaz_instance:*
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

### Setup global orchestration configurations for 1st VM

To apply global orchestration configurations set the
`persist.sdv.orchestrator_config_path` system property and reboot VM.

```bash
# Root device
adb -s $SERIAL1 root
# Enable debug and verbose logs
adb -s $SERIAL1 shell setprop persist.log.tag V
# Set system property
adb -s $SERIAL1 shell setprop persist.sdv.orchestrator_config_path "etc/orch/vm_foo_baz_orch_config.textproto"
# Reboot device
adb -s $SERIAL1 reboot
```

### Setup global orchestration configurations for 2nd VM

To apply global orchestration configurations set the
`persist.sdv.orchestrator_config_path` system property and reboot VM.

```bash
# Root device
adb -s $SERIAL2 root
# Enable debug and verbose logs
adb -s $SERIAL2 shell setprop persist.log.tag V
# Set system property
adb -s $SERIAL2 shell setprop persist.sdv.orchestrator_config_path "etc/orch/vm_bar_orch_config.textproto"
# Reboot device
adb -s $SERIAL2 reboot
```

### Verify ServiceBundleFoo is started on the 1st VM

```bash
# Find service bundle in logcat
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.foo.*ServiceBundleFoo.*is started' || echo 'Bundle NOT FOUND'
```

### Verify ServiceBundleBaz is started on the 1st VM

```bash
# Find service bundle in logcat
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.baz.*ServiceBundleBaz.*is started' || echo 'Bundle NOT FOUND'
```

### Verify ServiceBundleBar is started on the 2nd VM

```bash
# Find service bundle in logcat
adb -s $SERIAL2 logcat -d *:F lifecycle_manager:* | grep 'Service bundle.*com.android.sdv.sample.bar.*ServiceBundleBar.*is started' || echo 'Bundle NOT FOUND'
```

### Check Publishing

Check `ServiceBundleFoo` sent the FooMessage:

```bash
adb -s $SERIAL1 logcat *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* | grep "Sent.*FooMessage.*42"
```

### Check Subscription

Check `ServiceBundleBaz` received the FooMessage:

```bash
adb -s $SERIAL1 logcat *:F com_android_sdv_sample_baz_ServiceBundleBaz_instance:*  | grep "Received.*FooMessage.*42"
```

### Check Observation

Check `ServiceBundleBar` received the FooMessage:

```bash
adb -s $SERIAL2 logcat *:F com_android_sdv_sample_bar_ServiceBundleBar_instance:*  | grep "Received.*FooMessage.*42"
```
