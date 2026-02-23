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

# APEXes

The directory contains two APEXes

-   `com.android.sdv.sample.apex.provider` packs the `Provider` Service Bundle
    which

    -   v1: Publishes `TirePressure` via Data Tunnel and serves `TireStatus` via
        RPC
    -   v2: Publishes `TirePressureV2` via Data Tunnel and serves `TireStatusV2`
        via RPC

-   `com.android.sdv.sample.apex.consumer` packs the `Consumer` Service Bundle
    which

    -   v1: Subscribes to `TirePressure` via Data Tunnel and consumes
        `TireStatus` with `GetTireStatusRequest` via RPC
    -   v2: Subscribes to `TirePressureV2` via Data Tunnel and consumes
        `TireStatusV2` with `GetTireStatusRequestV2` via RPC
