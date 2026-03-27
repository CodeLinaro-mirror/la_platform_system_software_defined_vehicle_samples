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

# VSIDL+Middleware based sample packed into an APEX and launched through the Lifecycle Manager

The sample consists of two service bundles named `ManagerLegacy` and
`MonitorLegacy`. They are part of the same package
`com.android.sdv.sample.vsidl` and packed into a single APEX. Those service
bundles are implemented as shared libraries rather than executables. They are
launched by SDV's lifecycle manager on-demand (currently with the shell
command).

From the catalog you may notice that the `ManagerLegacy` service bundle declares
a Unit Type (FQN: `com.android.sdv.sample.vsidl.Manager#TirePressure`) which
corresponds to a protobuf message `com.android.sdv.sample.vsidl.TirePressure`.
Furthermore it publishes two variants of that unit type: FRONT_LEFT,
FRONT_RIGHT. Or with respect to the new comm stack terms we may say that the
service bundle has two service units of the same [unit] type. The second service
bundle - `MonitorLegacy` - subscribes to those aforementioned service units and
logs every message received.

## Folder structure

*   `catalog/` - A usual simple VSIDL catalog.
*   `generated_rs/` - Generated middleware code.
*   `services/com.android.sdv.sample.vsidl/` - Implementation of service bundle
    libraries. One source file for each service bundle.
*   `services/com.android.sdv.sample.vsidl/apex/` - Everything related to the
    APEX package.

## Generating middleware

The following command could be used to generate a middleware for the sample:

```bash
croot system/software_defined_vehicle/samples/vsidl/stable/
vsidlc --catalog-path catalog/ --output-path . --genrule -p --target-api pdk29
```

## Build

To build the project, run the following command:

```bash
m installclean && m
```

## Start Cuttlefish device

To start a Cuttlefish device, run the following command:

```bash
sdv-cf create --instance_name=instance1 --authz_enable=lenient
```

## Running service bundles

Make sure that you have root privileges:

```bash
adb root
```

Service bundles may be started on a device with the following commands:

```bash
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.vsidl.ManagerLegacy/instance
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.vsidl.MonitorLegacy/instance
```

You may observe each message received by the subscribing service bundle being
logged:

```bash
adb logcat *:F com_android_sdv_sample_vsidl_ManagerLegacy_instance:* com_android_sdv_sample_vsidl_MonitorLegacy_instance:*
```

**NOTE:** The logic of service bundle does not implement the full lifecycle flow
currently. Meaning that `start`/`stop` commands would not properly resume the
execution flow.
