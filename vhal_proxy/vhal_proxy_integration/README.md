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

# SDV Middleware VHAL Proxy JSON generator example

The example consist of
- `catalog/`: defines service bundles and VHAL Proxy mapping in VSIDL/PROTO files
- `golden/`: generated VHAL Proxy JSON configuration file by `vhal_json_generator`

## Catalog breakdown
- Service Bundle `TirePressureFrontPublisher` which publishes FRONT_LEFT/FRONT_RIGHT instances of `TirePressure` unit type
- Service Bundle `TirePressureRearPublisher` which publishes REAR_LEFT/REAR_RIGHT instances of `TirePressure` unit type
- Vehicle property mapping which subscribes to FRONT_LEFT/FRONT_RIGHT/REAR_LEFT/REAR_RIGHT instances of `TirePressure` unit type
- Service Bundle `VhalProxy` which publishes UNIQUE instance of `Temperature` unit type
- Vehicle property mapping which publishes UNIQUE instance of `Temperature` unit type
- Service Bundle `TemperatureSubscriber` which subscribes to UNIQUE instance of `Temperature` unit type


## How to use VHAL Proxy JSON generator

- Protobuf message (e.g. `catalog/tire.proto`) and VHAL Proxy mapping (e.g. `catalog/vhal_mapping.vsidl`) definitions are the main source of the output JSON file.
- Usually Service Bundles on SDV side (e.g. `catalog/tire.vsidl`) are needed in order to communicate with VHAL Proxy.
- If publishing is included in VHAL Proxy mapping declaration, a 'VhalProxy' Service Bundle also needs to be defined which includes all the publications and VHAL-Proxy-owned Unit Types.
- NOTE: In the generated JSON file, values of bytes fields are base64-encoded.

## How to run VHAL Proxy JSON generator

```
cd $ANDROID_BUILD_TOP/system/software_defined_vehicle/core_services
m vhal_json_generator && vhal_json_generator --catalog-path samples/vsidl/vhal_proxy_integration/catalog/ --output-path samples/vsidl/vhal_proxy_integration/golden/
```

## How to test VHAL Proxy JSON generator

Golden tests for VHAL Proxy JSON generator is configured to be a unit test which can be run via `atest sdv_core_core_services_unit_vsidl_vhal_proxy_json_generator_test`.

If the test fails because of expected change, the golden file can be updated via `$ANDROID_BUILD_TOP/system/software_defined_vehicle/core_services/tools/vhal_json_generator/tests/test_goldens.py -u`.

