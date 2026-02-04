<!--Copyright (C) 2026 The Android Open Source Project

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License. -->


# Sample Power State Listener

The sample SDV application receives power state updates from the VPM (Vehicle
Mode and Power Management) agent.

The binary implements AIDL callbacks for power state information for SDV agents.

***Warning:*** The current APIs are not final ones and pending API council
approval.

**Usage**: To start receiving the power state updates in the SDV VM

1.  Launch Cuttlefish if not launched yet.

    ```bash
    cvd start
    ```

2.  Start the binary.

    ```bash
    adb shell

    vpm_power_state_client
    ```

3.  The output should look like this, if a new power state was sent via VePSM

    ```text
    VPM client received power state change
    ```
