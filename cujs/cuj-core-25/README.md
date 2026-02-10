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

# SDV CORE: Critical User Journey 25

The sample based on [CUJ-8](../cuj-core-8/README.md), which demonstrates 3
service bundles `Foo`, `Bar` and `Baz` with VSIDL, MW, Lifecycle, FQIN,
UnitType, APEX deployment, cross VM Pub/Sub, and on
[CUJ-24](../cuj-core-22/README.md) which demonstrates Orchestration
configurations, ACLs and focuses on cross VM RPC and cross VM Pub/Sub
communication of service bundles `Foo` and `Bar`.

This sample additionally demonstrates API load capability with sending hundreds
KBytes of data over RPC and Pub/Sub.

This sample introduces set of properties allowing to define the size of load and
intervals of sending the data.

## Components

### VSIDL, Service Bundles, MW, packaging

Please, read the [CUJ-8 README](../cuj-core-8/README.md) to get familiar with
[CUJs VSIDL catalog](/system/software_defined_vehicle/samples/cujs/catalog),
service bundles `ServiceBundleFoo`, `ServiceBundleBar` and `ServiceBundleBaz`.

### Pub/Sub

`ServiceBundleFoo` publishes `FooMessage` message.

`ServiceBundleBar` subscribes `FooMessage` messages and logs them when
available.

`ServiceBundleBaz` reads `FooMessage` messages and logs if there was a message
or nothing new was available.

### RPC implementation

`ServiceBundleFoo` implements `FooRPC` RPC service, which responses to `foo` rpc
request with the value and load from `GetFooRequest`.

`ServiceBundleBar` and `ServiceBundleBaz` search for the `FooRPC` RPC service
and requests `foo`. Request and response messages are logged.

### Orchestration

Orchestration provides
[a set of configuration files](../configs/orchestration/README.md).

The following configuration files are explicitly used for this CUJ:

*   `vm_bar_orch_config.textproto` global configuration to automatically start
    `ServiceBundleBar`,
*   `vm_foo_orch_config.textproto` global configuration to automatically start
    `ServiceBundleFoo`,
*   `vm_baz_orch_config.textproto` global configuration to automatically start
    `ServiceBundleBaz`,

### Gathering logs

To gather samples logs use the logcat filtering:

```bash
adb logcat *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* com_android_sdv_sample_bar_ServiceBundleBar_instance:*  com_android_sdv_sample_baz_ServiceBundleBaz_instance:*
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

### Create 3 VM instances

```bash
# Create 1st VM.
sdv-cf create --instance_name=instance1
# Create 2nd VM.
sdv-cf create --instance_name=instance2
# Create 3rd VM.
sdv-cf create --instance_name=instance3
# List devices to detect serials of each VM.
# Example of output:
#   List of devices attached
#   0.0.0.0:6520    device
#   0.0.0.0:6521    device
#   0.0.0.0:6523    device
adb devices
# Set the SERIAL of the 1st VM
export SERIAL1=0.0.0.0:6520
# Set the SERIAL of the 2nd VM
export SERIAL2=0.0.0.0:6521
# Set the SERIAL of the 3rd VM
export SERIAL3=0.0.0.0:6522
```

### Setup configurations for 1st VM (Foo)

To apply global orchestration configurations set the
`persist.sdv.orchestrator_config_path` system property.

To change publishing interval, amount and load size set the related system
properties `persist.com.android.sdv.sample.foo.pub_interval_ms`,
`persist.com.android.sdv.sample.foo.pub_amount`,
`persist.com.android.sdv.sample.foo.pub_message_value`,
`persist.com.android.sdv.sample.foo.payload_filling_value`,
`persist.com.android.sdv.sample.foo.rpc_response`, and
`persist.com.android.sdv.sample.foo.load_size`.

```bash
# Root device
adb -s $SERIAL1 root
# Enable debug and verbose logs
adb -s $SERIAL1 shell setprop persist.log.tag V
# Set system property
adb -s $SERIAL1 shell setprop persist.sdv.orchestrator_config_path "etc/orch/vm_foo_orch_config.textproto"
# Set publishing interval to 1 second
adb -s $SERIAL1 shell setprop persist.com.android.sdv.sample.foo.pub_interval_ms 1000
# Set publishing amount to 10
adb -s $SERIAL1 shell setprop persist.com.android.sdv.sample.foo.pub_amount 10
# Set publishing load size to 200 KBytes
adb -s $SERIAL1 shell setprop persist.com.android.sdv.sample.foo.load_size 200000
# Reboot device
adb -s $SERIAL1 reboot
```

### Setup configurations for 2nd VM (Bar)

To apply global orchestration configurations set the
`persist.sdv.orchestrator_config_path` system property.

To change requests interval and load size set the related system properties
`persist.com.android.sdv.sample.bar.rpc_interval_ms` and
`persist.com.android.sdv.sample.bar.load_size`.

```bash
# Root device
adb -s $SERIAL2 root
# Enable debug and verbose logs
adb -s $SERIAL2 shell setprop persist.log.tag V
# Set system property
adb -s $SERIAL2 shell setprop persist.sdv.orchestrator_config_path "etc/orch/vm_bar_orch_config.textproto"
# Set requests interval to 1 second
adb -s $SERIAL2 shell setprop persist.com.android.sdv.sample.bar.rpc_interval_ms 1000
# Set request load size to 200 KBytes
adb -s $SERIAL2 shell setprop persist.com.android.sdv.sample.bar.load_size 200000
# Reboot device
adb -s $SERIAL2 reboot
```

### Setup configurations for 3rd VM (Baz)

To apply global orchestration configurations set the
`persist.sdv.orchestrator_config_path` system property.

To change requests interval and load size set the related system properties TBD

```bash
# Root device
adb -s $SERIAL3 root
# Enable debug and verbose logs
adb -s $SERIAL3 shell setprop persist.log.tag V
# Set system property
adb -s $SERIAL3 shell setprop persist.sdv.orchestrator_config_path "etc/orch/vm_baz_orch_config.textproto"
# Set requests interval to 1 second
adb -s $SERIAL3 shell setprop persist.com.android.sdv.sample.baz.rpc_interval_ms 1000
# Set request load size to 200 KBytes
adb -s $SERIAL3 shell setprop persist.com.android.sdv.sample.baz.load_size 200000
# Reboot device
adb -s $SERIAL3 reboot
```

### Check Pub/Sub

#### Check ServiceBundleFoo publishing

```bash
adb -s $SERIAL1 logcat *:F com_android_sdv_sample_foo_ServiceBundleFoo_instance:* | grep "Sent.*FooMessage.*42"
```

#### Check ServiceBundleBar subscription

```bash
adb -s $SERIAL2 logcat *:F com_android_sdv_sample_bar_ServiceBundleBar_instance:* | grep "Received.*FooMessage.*42"
```

#### Check ServiceBundleBaz subscription

```bash
adb -s $SERIAL3 logcat *:F com_android_sdv_sample_baz_ServiceBundleBaz_instance:* | grep "Received.*FooMessage.*42"
```

### Check RPC

#### Check RPC call from ServiceBundleBar

```bash
adb -s $SERIAL2 logcat *:F com_android_sdv_sample_bar_ServiceBundleBar_instance:* | grep "GetFooRequest.*GetFooResponse"
```

#### Check RPC call from ServiceBundleBaz

```bash
adb -s $SERIAL3 logcat *:F com_android_sdv_sample_baz_ServiceBundleBaz_instance:* | grep "GetFooRequest.*GetFooResponse"
```

## Known issues

### Data Tunnel cross-VM `overflow`

The size and the amount of published `FooMessage` changed with
`persist.com.android.sdv.sample.foo.pub_interval_ms` and
`persist.com.android.sdv.sample.foo.pub_amount` can be bigger than the cross-VM
bandwidth, this may lead to loosing some of the messages and `Read failed after
an overflow` error.
