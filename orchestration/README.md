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

# Orchestration Sample Configuration

Orchestration agent loads the file configured in the system property
`persist.sdv.orchestrator_config_path` at launch. By default, it's loading the
sample implementation from
[`orch_config.textproto`](/samples/orchestration/config/orch_config.textproto).

It also loads the orchestrator configuration from each service bundle's apex (if
configured) via Service Bundle Registry. For more information, please refer to
[Orchestration metadata in SBR at the Partner's Site Documentation](https://docs.partner.android.com/automotive/sdv/workstreams/core/service-bundle-metadata#orchestration-metadata).

To update or change the orchestator configuration, please read the
[How to update the configuration](#how-to-update-the-configuration) section.

## How to run the sample

The orchestrator agent starts with `init.rc` after launching the cuttlefish
instance via:

```bash
cvd create
```

you should be able to see the orchestrator running with:

```bash
adb logcat | grep sdv_orchestration_agent
```

Finally, send as many state updates as needed
([Vehicle & Power States](#vehicle--power-states) and
[Custom States](#custom-states)) and check how the orchestrator starts and stops
service bundles based on its configuration.

## Vehicle & Power States

Vehicle and power updates can be sent using the
[VePSM sample](/samples/vpm/vepsm/README.md).

For example, for sending the `vehicle-on` vehicle update, the following needs to
be executed:

```bash
adb shell
$ vepsm vehicle-state vehicle-on
```

And for sending the `power-on` power update, the following needs to be executed:

```bash
adb shell
$ vepsm power-state power-on
```

Please note that you need to be in root mode for vepsm to work: `adb root`.

### Supported Vehicle and Power States

For information regarding the supported vehicle and power states from the VePSM
sample, please check the
[VePSM README](/samples/vpm/vepsm/README.md).

## Custom States

Custom states can be sent using the [Custom States Samples](./custom_state/).
Please follow the [README](./custom_state/README.md) to get information
describing how to run the sample and how custom modes are configured, or refer
to the
[Custom Modes Documentation in the Partner's portal](https://docs.partner.android.com/automotive/sdv/core-areas/orchestrator#custom-modes).

Additionally apex package
`com.sdv.google.sample.orchestration`([Android.bp](./orchestrated_bundles/apex/Android.bp))
showcases setting custom mode from bundle, and starting bundle based on custom
mode. Also see its [README](./orchestrated_bundles/README.md) for further
details.

## Expected Behavior of Sample Configuration

Orchestration agent will start or stop the `lifecycle_sample` service bundle
depending on the latest vehicle mode update.

1. Upon launching SDV, `lifecycle_sample` will not be running.
2. When setting either:

    - vehicle mode: `LIFE_ON_BOARD` or `VEHICLE_ON`,
    - power mode: `ON`,
    - custom mode: `CHARGING ON`

    the orchestrator will start the `lifecycle_sample` (`sample-main` instance)
    service bundle via lifecycle manager.

3. When none of the previously mentioned modes are configured, the orchestrator
    will stop the `lifecycle_sample` via lifecycle manager.

## How to update the configuration

The orchestrator will load, at runtime, the VM-level configuration and also the
configurations stored inside each service bundle apex (for all bundles installed
with Service Bundle Registry in the corresponding VM).

To update the configuration, the following steps are needed:

1. Update the VM-level configuration. There are two options for this:

    - Update the orchestration configuration content at
        [config/orch_config.textproto](config/orch_config.textproto).
    - Set a new orchestrator configuration file through `adb shell setprop
        persist.sdv.orchestrator_config_path ${new_path}`, being `${new_path}`
        the path to the new config file. Please make sure that the file lives in
        the system image (either by `adb push` or using `prebuilt_etc`).

2. Update, for each service bundle, the proto configuration inside its apex.
    Please refer to the
    [Orchestration metadata in SBR at the Partner's Site Documentation](https://docs.partner.android.com/automotive/sdv/workstreams/core/service-bundle-metadata#orchestration-metadata).

3. Rebuild (`m -j`) to make the update file available to the orchestration
    agent binary.
