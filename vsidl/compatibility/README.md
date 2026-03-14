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

# VSIDL Compatibility Sample

This sample demonstrates compatibility between service bundles using different
versions of VSIDL catalogs. It consists of a "latest" bundle and "stable"
(PDK29) bundles communicating via the SDV Middleware.

## Folder Structure

*   `latest/` - Service bundles and catalog configuration for the "latest" API version.
*   `stable/` - Service bundles and catalog configuration for the "stable" (PDK29) API version.

## Regenerate

Using regenerator:

```bash
m regenerator
regenerator --root $ANDROID_BUILD_TOP/system/software_defined_vehicle/samples/vsidl/compatibility
```

Using `vsidlc` manually:

```bash
# in latest/
vsidlc -c catalog/ -o . -p -d ../stable/ --genrule --target-api latest

# in stable/
vsidlc -c catalog/ -o . -p -d ../latest/ --genrule
```

## Build

To build the sample APEXes, run the following command:

```bash
m com.android.sdv.sample.compatibility.latest com.android.sdv.sample.compatibility.stable
```

## Running Service Bundles

Start a Cuttlefish device:

```bash
sdv-cf create
```

Ensure you have root privileges:

```bash
adb root
```

Start the service bundles using the Lifecycle Manager:

```bash
# Start LATEST bundle
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.compatibility.latest.FullBundle/instance

# Start STABLE bundle
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.compatibility.stable.FullBundleStable/instance

# Start MULTIPUB STABLE bundle (for multi-pub tests)
adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.compatibility.stable.MultipubBundleStable/instance
```

## Observing the Output

### Single-Pub: TirePressure

This test verifies that the "latest" bundle can receive messages from the "stable" bundle and vice-versa for single-publisher topics.

#### Check Publishing (Optional)

**LATEST**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Publishing.*TirePressure.*FRONT_LEFT"
```

**STABLE**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_stable_FullBundleStable_instance:* | grep "Publishing.*TirePressure.*FRONT_RIGHT.*"
```

#### Check Subscribing (Required)

**LATEST**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Received.*TirePressure.*FRONT_RIGHT"
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Received.*TirePressure.*REAR_RIGHT"
```

**STABLE**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_stable_FullBundleStable_instance:* | grep "Received.*TirePressure.*FRONT_LEFT.*"
adb logcat *:F com_android_sdv_sample_compatibility_stable_FullBundleStable_instance:* | grep "Received.*TirePressure.*REAR_LEFT.*"
```

### Multi-Pub: CabinTemp

This test verifies that a "latest" subscriber can receive and distinguish messages from multiple "stable" publishers on the same topic.

#### Check Publishing (Optional)

**STABLE**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_stable_FullBundleStable_instance:* | grep "Publishing.*CabinTemp.*"
adb logcat *:F com_android_sdv_sample_compatibility_stable_MultipubBundleStable_instance:* | grep "Publishing.*CabinTemp.*"
```

#### Check Subscribing (Required)

**LATEST**

```bash
# Verify messages from FullBundleStable
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Received.*CabinTemp.*FullBundleStable.*"

# Verify messages from MultipubBundleStable
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Received.*CabinTemp.*MultipubBundleStable.*"
```

### RPC: TireStatus

This test verifies that the "latest" bundle can perform RPC calls to the "stable" bundle and vice-versa.

#### Latest

**Sending Request**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Sending request on.*TireStatus"
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Received response on.*TireStatus.*"
```

**Receiving Request**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_latest_FullBundle_instance:* | grep "Received request on.*TireStatus.*"
```

#### Stable

**Sending Request**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_stable_FullBundleStable_instance:* | grep "Sending request on.*TireStatus"
adb logcat *:F com_android_sdv_sample_compatibility_stable_FullBundleStable_instance:* | grep "Received response on.*TireStatus.*"
```

**Receiving Request**

```bash
adb logcat *:F com_android_sdv_sample_compatibility_stable_FullBundleStable_instance:* | grep "Received request.*TireStatus.*"
```
