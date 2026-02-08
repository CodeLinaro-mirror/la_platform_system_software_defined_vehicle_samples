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

# Sample Vehicle State Listener

The sample SDV application receives vehicle state updates from the VPM (Vehicle
Mode and Power Management) agent.

The binary implements a subscription for the VSIDL interface using Data Tunnel
communication to exchange vehicle state information defined by SDV VPM (Vehicle
Mode and Power Management).

```text
package: "com.android.sdv.vpm.vehicle.client.subscriber"

sdv_service_bundle {
    name: "VehicleStateSubscriber"
    # Subscriber to the vehicle state updates.
    subscriber {
        type: "com.android.sdv.vpm.vehicle.VehicleStateChange"
    }
}

```

Middleware generated code is used for implementing the VSIDL interface and can
be found in the `./generated_rs` folder. The code was generated using the
`vsidlc` as follows:

```bash
vsidlc --catalog-path vpm/stable/vsidl/  --output-path vpm/
```

Only the generated code for the vehicle state subscription is used in this
binary.

***Warning:*** The current set of vehicle states are not final, and are pending
OEM clarifications and API council approval.

**Usage**: To start receiving the vehicle state updates in the SDV VM

1.  Launch Cuttlefish if not launched yet.

    ```bash
    cvd start
    ```

2.  Start the binary.

    ```bash
    adb shell

    vpm_vehicle_state_client
    ```

3.  The output should look like this, if a new vehicle state was sent via VePSM

    ```text
    Received vehicle state LOW_POWER
    ```
