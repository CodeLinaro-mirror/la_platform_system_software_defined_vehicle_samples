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

# SDV CORE: Critical User Journey 24

These steps are to be executed after following the steps from
[CUJ-22 README](../cuj-core-22/README.md).

## Find cvd instances for each device

To resume the VMs from RAM, we need to know the cvd instance by running:

```bash
cvd fleet
```

Check in the output the *instance_name* assigned for each devices (matching the
*adb_serial* field with the *instance_name*).

## Suspend the 1st VM to RAM

Send power states to suspend the VM to ram:

```bash
# Set the SERIAL of the 1st VM
SERIAL1=0.0.0.0:6520
# Root device
adb -s $SERIAL1 root
adb -s $SERIAL1 shell
# Suspend to RAM
$ vepsm power-state power-on
$ vepsm power-state prepare ram
$ vepsm power-state finish ram
```

## Wake up the 1st VM from suspension

In a new terminal (assuming the *SERIAL1* corresponds to *instance_name=1*) run
the following:

```bash
cvd -instance-name "instance1" powerbtn
```

To verify that the VM was resumed, in the terminal where the vepsm was
previously triggered, the following log can be found: `Received
power-state-report from VPM SUSPEND_TO_RAM_EXIT, reason HOST_REQUESTED`.

## Verify service bundle Foo is stopped and started on the 1st VM

The internal lifecycle manager state for a *stopped* service is *CREATED*. For
this reason, we need to check that the service transitioned to a *CREATED* state
instead of *STOPPED*. While the VM is suspending, we cannot interact with adb,
so we need to do the checks (that the service bundle was *created* and
*started*) once the VM has woken up:

```bash
# We cannot use adb when suspended for checking that the bundle was moved to created, but we can check once it resumed from RAM.
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep "ServiceBundleFoo state is CREATED" || echo 'Bundle NOT FOUND'
# Find Foo in logcat
adb -s $SERIAL1 logcat -d *:F lifecycle_manager:* | grep "ServiceBundleFoo state is STARTED" || echo 'Bundle NOT FOUND'
```

## Suspend the 2nd VM to RAM

Send power states to suspend the VM to ram:

```bash
# Set the SERIAL of the 2nd VM
SERIAL2=0.0.0.0:6521
# Root device
adb -s $SERIAL2 root
adb -s $SERIAL2 shell
# Suspend to RAM
$ vepsm power-state power-on
$ vepsm power-state prepare ram
$ vepsm power-state finish ram
```

## Wake up the 2nd VM from suspension

In a new terminal (assuming the *SERIAL2* corresponds to *instance_name=2*) run
the following:

```bash
cvd -instance-name "instance2" powerbtn
```

## Verify service bundle Bar is stopped and started on the 2nd VM

As explained in the 1st VM case, we need to check that the service bundle was
*CREATED* and then *STARTED*:

```bash
# We cannot use adb when suspended for checking that the bundle was moved to created, but we can check once it resumed from RAM.
adb -s $SERIAL2 logcat -d *:F lifecycle_manager:* | grep "ServiceBundleBar state is CREATED" || echo 'Bundle NOT FOUND'
# Find Bar in logcat
adb -s $SERIAL2 logcat -d *:F lifecycle_manager:* | grep "ServiceBundleBar state is STARTED" || echo 'Bundle NOT FOUND'
```

## Verify cross-VM communication is still working

Please follow the steps from [CUJ-22](../cuj-core-22/README.md) to verify that
the cross-VM communication is still working:

-   [Check that *publishing* is still working](../cuj-core-22/README.md#check-publishing).
-   [Check that the *subscription* is still working](../cuj-core-22/README.md#check-subscription).
-   [Check that the *RPC request* is still working](../cuj-core-22/README.md#check-rpc-request).
-   [Check that the *RPC response* is still working](../cuj-core-22/README.md#check-rpc-response).

## Tips

To check the power states received by the device, you can start the the power
state client through:

```bash
adb -s $SERIAL1 shell vpm_power_state_client
```

```bash
adb -s $SERIAL2 shell vpm_power_state_client
```

and verify the following logs:

```bash
VPM client received power state change r#ON
VPM client received power state change r#SUSPEND_TO_RAM_ENTER
VPM client received power state change r#WAIT_FOR_FINISH
VPM client received power state change r#SUSPEND_TO_RAM_POST_FINISH
```
