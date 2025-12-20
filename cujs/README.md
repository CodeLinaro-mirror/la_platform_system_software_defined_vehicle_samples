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

# Critical User Journey(s)

The folder contains several samples demonstrating critical user journeys (CUJs).

## CUJs

The following CUJs showcase Lifecycle management, FQIN, UnitType, ACL, APEX
deployment cross VMs:

*   [CUJ-CORE-008: Pub-Sub active polling and subscription](cuj-core-8/README.md)
*   [CUJ-CORE-022: Pub-Sub and RPC](cuj-core-22/README.md)
*   [CUJ-CORE-024: Pub-Sub and RPC with power suspend & resume](cuj-core-24/README.md)
*   [CUJ-CORE-024-HW: Pub-Sub and RPC with power suspend & resume on HW](cuj-core-24-hw/README.md)
*   [CUJ-CORE-025: Pub-Sub and RPC load capability](cuj-core-25/README.md)
*   [CUJ-CORE-027: Pub-Sub with MultiPub](cuj-core-27/README.md)

The following CUJs showcase different update scenarios:

*   [CUJ-UPD-005: Basic update failures](cuj-upd-005/README.md)
*   [CUJ-UPD-006: Vehicle update failure](cuj-upd-006/README.md)
*   [CUJ-UPD-010: Update suspend and resume](cuj-upd-010/README.md)

The following samples validates SDV performance:

*   [Pub-Sub messages loss](cuj-core-pubsub-message-loss/README.md)

The following CUJs showcase robustness:

*   [CUJ-ROB-040: Publisher (start/stop/start) with Subscriber](cuj-rob-040/README.md)
*   [CUJ-ROB-041: Publisher (start/stop/start) with Observer](cuj-rob-041/README.md)
*   [CUJ-ROB-050: Publisher (start/kill/start) with Subscriber](cuj-rob-050/README.md)
*   [CUJ-ROB-051: Publisher (start/kill/start) with Observer](cuj-rob-051/README.md)
*   [CUJ-ROB-060: Publisher with Subscriber (start/kill/start)](cuj-rob-060/README.md)
*   [CUJ-ROB-061: Publisher wiht Observer (start/kill/start)](cuj-rob-061/README.md)


## Folders overview

*   `apexes`: SDV packages containing service bundles,
*   `catalog`: VSIDL catalog with service bundles,
*   `configs`: service bundles configurations,
*   `cuj-*-*`: instructions and configurations related to one of the CUJs,
*   `generated_rs`: Middleware generated code,
*   `service_bundles`: SDV sample service bundles implementation.

## Authorization enforcement

The SDV Comm Stack authorization is not enforced by default right now. However,
you might see errors related to authorization violation. These logs are
informational right now and they can help you to find gaps in ACLs configuration
for your use case.

To enable authorization, specify `androidboot.sdv.authz.enable=true` in
`--extra_kernel_cmdline` when create a VM.

Samples with enabled authorization:

*   [CUJ-CORE-022: Pub-Sub and RPC](cuj-core-22/README.md)
*   [SDV Gateway DT](../sdv_gateway/dt/README.md)
