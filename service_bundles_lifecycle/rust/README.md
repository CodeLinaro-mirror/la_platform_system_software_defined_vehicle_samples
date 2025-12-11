<!--
  Copyright (C) 2024 The Android Open Source Project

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

# Rust Service Bundle lifecycle sample

The sample shows the way application can react on the lifecycle start and stop
events from SDV runtime.

*   `service.rs` - simple implementation of the SDV Service Bundle without any
    RPC or SD.
*   `lib.rs` - provides C API to be called when service bundle sample is loaded
    as dynamic library.

## Behavior

SampleServiceBundle reacts on the lifecycle events by overriding the set of
function:

*onStart* - Reacting on the service bundle start-up.

*onStop* - Reacting on the service bundle stop.

For more details, please refer to the documentation of ServiceBundle in
lifecycle_management/clientlib/srcs/rust/service_bundle.rs file.

## Setup and execution

### Setup

Start the cloud virtual device with Core Profile and lifecycle manage agent:

```bash
// stop and remove the previously run virtual device
cvd remove
// create and launch the new device
cvd create
// wait a few second for message "Virtual device booted successfully"
// Check in logs that the Lifecycle Manager manager is active
adb logcat | grep "lifecycle_manager"
// Start fetching all logs
adb logcat
```

#### Troubleshooting

If you cannot see the Lifecycle Manager in `adb logcat`, but you see SELinux
policy errors (for instance `avc: denied`) then you can try running the virtual
device in permissive SELinux mode: `cvd create -guest-enforce-security false`.

You can also try running the Lifecycle Manager manually in the new shell:

```bash
// restart adbd with root permissions
adb root
// start shell
adb shell
// start lifecycle manager
sdv_lifecycle_agent
```

### Sample Service Bundle execution

> **Warning:** Lifecycle is not a Service Bundle and Orchestrator agent will
> communicate with the lifecycle manager.

Triggers the sample service bundle process from the lifecycle manager in another
shell:

```bash
// restart adbd with root permissions, if you haven't already, because otherwise shell doesn't have
// the permissions to make a Binder call to the Lifecycle Manager
adb root

// start shell
adb shell

// Creates LifecycleRustSampleServiceBundle service bundle (emulates the orchestrator calling `createService` method on the Lifecycle Manager API )
sdv_service_bundle create local-vm:com.sdv.google.sample.lifecycle.apex.LifecycleRustSampleServiceBundle/instance-1

// If the command executed successfully, you should see message that "Service bundle successfully created"
// If you use adb logcat, then you should see "lifecycle_manager: main::lifecycle_manager::agent: launch_service() called" message printed

// Starts LifecycleRustSampleServiceBundle service bundle (emulates the orchestrator calling `startService` method on the Lifecycle Manager API )
sdv_service_bundle start local-vm:com.sdv.google.sample.lifecycle.apex.LifecycleRustSampleServiceBundle/instance-1

// If the command executed successfully, you should see no error messages
// If you use adb logcat, then you should see "lifecycle_manager: main::lifecycle_manager::agent: start_service() called" message printed

// Stops LifecycleRustSampleServiceBundle service bundle (emulates the orchestrator calling `createService` method on the Lifecycle Manager API )
sdv_service_bundle create local-vm:com.sdv.google.sample.lifecycle.apex.LifecycleRustSampleServiceBundle/instance-1

// Destroys lifecycle_sample (emulates the orchestrator calling `shutdownService` )
sdv_service_bundle destroy local-vm:com.sdv.google.sample.lifecycle.apex.LifecycleRustSampleServiceBundle/instance-1

// If the command executed successfully, you should see no error messages
// If you use adb logcat, then you should see "lifecycle_manager: main::lifecycle_manager::agent: shutdown_service() called" message printed
```

## Known issues

### Service bundle Instance

For now, we does not support instances for service bundles.

### Same name service bundles

We do allow starting several service bundles with the same name (binary path),
but only the first one will be stopped.
