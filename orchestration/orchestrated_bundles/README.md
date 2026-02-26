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

# AAOS SDV orchestrated_bundles sample

Sample code that illustrates the orchestration via custom modes feature.

For getting started with bundle development, see:

* <https://docs.partner.android.com/automotive/sdv/workstreams/core/service-bundle-development>

For documentation on how to configure the orchestration of bundles, see:

* <https://docs.partner.android.com/automotive/sdv/core-areas/orchestrator>

## Details

The sample contains two service bundles, control_bundle and consumer_bundle.
They are both configured to be orchestrated, therefore sample requires no user
action. consumer_bundle, is configured to start when mode "TIRE_PRESSURE" is in
"front-left" state (see:
[config](./apex/custom_mode_sample_consumer_bundle.orch_conf.textproto)).
control_bundle, configured to be started by default(see
[config](./apex/custom_mode_sample_control_bundle.orch_conf.textproto)), spawns
an execution thread which establishes rpc communication with Orchestrator and
sends a custom mode update. As this custom mode update is what consumer_bundle
is configured to be started on, Orchestrator agent starts consumer_bundle.

Logcat output confirms this sequence of events:

* 02-11 09:12:33.841 608 608 I
    com_android_sdv_sample_orchestrator_CustomModeControlBundle_always-started-instance:
    custom_mode_sample_control_bundle: control bundle, on_start. Started by
    default by orchestrator, see orchestrator configuration file.

* 02-11 09:12:36.389 653 653 I
    com_android_sdv_sample_orchestrator_OrchestratedServiceBundle_my-instance:
    custom_mode_sample_consumer_bundle: consumer bundle, on_start. See
    ochestration config file, this bundle is conditionally started by a custom
    mode being in a certain state.
