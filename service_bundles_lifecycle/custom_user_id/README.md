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

# Custom user id lifecycle sample

The sample checks current user id of the service bundle to verify that it is
equal to the expected value of the user that is created manually together with
its data directory in the init script.

## Behavior

New service bundle user is created in the config.fs file in the UID range
reserved for the /product partition (7000-7499) with a symbolic name
*product_sdv_sample_user* and UID of 7050. In addition, service bundle data
directory is manually created in the init script with a created user id as an
owner.

When the service bundle is started, this sample checks for the user id that got
assigned to the service bundle process to verify that it equals the created user
id of the owner of the data directory that corresponds to the service bundle
FQIN.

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

### Sample execution

```bash
// restart adbd with root permissions, if you haven't already, because otherwise shell doesn't have
// the permissions to make a Binder call to the Lifecycle Manager
adb root

// start shell
adb shell

// Creates LifecycleCustomUserIdSampleServiceBundle service bundle
sdv_service_bundle create local-vm:com.sdv.google.sample.lifecycle.userid.apex.LifecycleCustomUserIdSampleServiceBundle/instance-1

// Check the logcat logs with the following command:
// logcat | grep "Current process user id"
// If execution was successful, you should see the message
// "Current process user id 7050. Expected user id to be 7050."
// Both ids must match and be equal to 7050.
```
