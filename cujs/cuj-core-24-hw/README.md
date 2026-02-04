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

# SDV CORE: Critical User Journey 24 For Hardware [Currently supported by 8255]

# Setup

See go/sdv-shared-hardware for access to SDV lab hardware (`$PROXY_HOST`).

Note: Access to SDV lab hardware (`$PROXY_HOST`) may be restricted. Ensure
you have the necessary permissions or use an alternative method to connect to the hardware.

Flash the HW with the image in a way that allows us to suspend and resume.
Replace IP with the actual address of the board.
The `collect-boot-logs` with the `-f` flag will flash the board with the
locally built image. You need to do `envsetup` and `lunch` to select the
correct target.

```bash
export HW_IP=IP
./collect-boot-logs -i $HW_IP -c sdv_8255/sdv-1.json -f -x
./collect-boot-logs -i $HW_IP -c sdv_8255/sdv-2.json -f -x
```

Start the images, one of them might be already started by the flash script but
doing this again without flashing will make sure both are running.

```bash
export HW_IP=IP
./collect-boot-logs -i $HW_IP -c sdv_8255/sdv-1.json -x
./collect-boot-logs -i $HW_IP -c sdv_8255/sdv-2.json -x
```

Connect to the hardware lab and port-forward the IP for the guests

```bash
ssh $PROXY_HOST -L 12222:$HW_IP:22 -L 15555:$HW_IP:5555 -L 15556:$HW_IP:5556
```

Setup adb

```bash
SERIAL1=127.0.0.1:15555
SERIAL2=127.0.0.1:15556
adb connect $SERIAL1
adb connect $SERIAL2
```

## Execute CUJ-22

These steps are to be executed after following the steps starting from
[CUJ-22 README](../cuj-core-22/README.md#setup-global-orchestration-configurations-for-1st-vm).

## Suspend the 1st VM to RAM

Send power states to suspend the VM to ram:

```bash
# Root device
adb -s $SERIAL1 root
adb -s $SERIAL1 shell
# Suspend to RAM
$ vepsm power-state power-on
$ vepsm power-state prepare ram
$ vepsm power-state finish ram
```

## Wake up the 1st VM from suspension

In a new terminal (assuming the *SERIAL1* corresponds to *127.0.0.1:15555*) run
the following:

Connect to the host

```bash
ssh -p 12222 root@127.0.0.1 # password: root
```

Wake-up the vm

```bash
echo >> /dev/ttyp6
```

On another terminal, reconnect to adb if needed because connection is sometimes
lost.

```bash
adb disconnect && adb connect $SERIAL1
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
adb connect $SERIAL2

# Root device
adb -s $SERIAL2 root
adb -s $SERIAL2 shell

# Suspend to RAM
$ vepsm power-state power-on
$ vepsm power-state prepare ram
$ vepsm power-state finish ram
```

## Wake up the 2md VM from suspension

In a new terminal (assuming the *SERIAL1* corresponds to *127.0.0.1:15556*) run
the following:

Connect to the host

```bash
ssh -p 12222 root@127.0.0.1 # password: root
```

Wake-up the vm

```bash
echo >> /dev/ttyp7
```

Reconnect to adb if needed because connection is sometimes lost.

```bash
adb disconnect && adb connect $SERIAL2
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
