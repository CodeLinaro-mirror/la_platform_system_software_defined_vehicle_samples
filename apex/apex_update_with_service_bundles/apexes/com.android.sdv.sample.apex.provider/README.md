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

# APEX with data provider Service Bundle

The APEX `com.android.sdv.sample.apex.provider` contains a service bundle which
publishes data through Data Tunnel and serves data through RPC. It has two
versions v1 and v2 with differences

-   v1 has APEX version of 1 and v2 has APEX version of 2

-   v1 logs "Hello World" and v2 logs "Hello World 2"

-   v1 is preinstalled in /product partition and v2 is not included in the image
