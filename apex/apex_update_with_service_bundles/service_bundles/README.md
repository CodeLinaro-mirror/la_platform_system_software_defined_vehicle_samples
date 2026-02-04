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

# Service Bundles

The directory contains two service bundles

- `Provider`

  - Publishes `TirePressure` via Data Tunnel and serves `TireStatus` via RPC

- `Consumer`

  - Subscribes to `TirePressure` via Data Tunnel and consumes `TireStatus`
        with `GetTireStatusRequest` via RPC

Directory structure

- `v1/catalog` and `v2/catalog`: VSIDL files that define the two Service
    Bundles

- `v1/generated_rs`: boilerplate code generated from the catalog by `m vsidlc
    && vsidlc --catalog-path
    $ANDROID_BUILD_TOP/system/software_defined_vehicle/samples/apex/apex_update_with_service_bundles/service_bundles/v1/catalog/
    --output-path
    $ANDROID_BUILD_TOP/system/software_defined_vehicle/samples/apex/apex_update_with_service_bundles/v1/service_bundles/`.

- `v2/generated_rs`: boilerplate code generated from the catalog by `m vsidlc
    && vsidlc --catalog-path
    $ANDROID_BUILD_TOP/system/software_defined_vehicle/samples/apex/apex_update_with_service_bundles/service_bundles/v2/catalog/
    --output-path
    $ANDROID_BUILD_TOP/system/software_defined_vehicle/samples/apex/apex_update_with_service_bundles/v2/service_bundles/`.
    NOTE: all the generated targets are suffixed with `_v2` by the script
    `v2/rename_generated_rs_targets` to avoid collision with v1 targets.

- `v1/service_bundle_libraries` and `v2/service_bundle_libraries`: sample
    Service Bundle libraries. Note: the logic of the libraries does not
    implement the full lifecycle flow, meaning that `start`/`stop` commands
    would not properly resume the execution flow.
