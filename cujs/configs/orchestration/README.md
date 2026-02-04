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

# SDV CORE CUJs orchestration configurations

This folder contains a set of configuration files for showcasing SDV core CUJs.

## SDV service bundles orchestration configurations

CUJ service bundles have orchestration configuration files, which are packed in
the relevant apexes.

*   [`bar_config.textproto`](./bar_config.textproto) service bundle
    `ServiceBundleBar` configuration,
*   [`baz_config.textproto`](./baz_config.textproto) service bundle
    `ServiceBundleBaz` configuration,
*   [`foo_config.textproto`](./foo_config.textproto) service bundle
    `ServiceBundleFoo` configuration.
*   [`qux_config.textproto`](./qux_config.textproto) service bundle
    `ServiceBundleQux` configuration.

## SDV VMs orchestration configurations

To customize the SDV VMs startup behavior the following VM orchestration
configuration files are deployed into the SDV Core CM image.

*   [`vm_bar_orch_config.textproto`](./vm_bar_orch_config.textproto) global
    configuration to automatically start `ServiceBundleBar`,
*   [`vm_baz_orch_config.textproto`](./vm_baz_orch_config.textproto) global
    configuration to automatically start `ServiceBundleBaz`,
*   [`vm_foo_orch_config.textproto`](./vm_foo_orch_config.textproto) global
    configuration to automatically start `ServiceBundleFoo`,
*   [`vm_qux_orch_config.textproto`](./vm_qux_orch_config.textproto) global
    configuration to automatically start `ServiceBundleQux`,
*   [`vm_foo_bar_orch_config.textproto`](./vm_foo_bar_orch_config.textproto)
    global configuration to automatically start `ServiceBundleFoo` and
    `ServiceBundleBar`.
*   [`vm_foo_baz_orch_config.textproto`](./vm_foo_baz_orch_config.textproto)
    global configuration to automatically start `ServiceBundleFoo` and
    `ServiceBundleBaz`.

### Instruction(s)

CUJs execution and specific orchestration configurations instructions can be
found in the relevant CUJs. For example, in
[CUJ-CORE-008](../../cuj-core-8/README.md),
[CUJ-CORE-022](../../cuj-core-22/README.md) or
[CUJ-CORE-024](../../cuj-core-24/README.md).
