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

# Orchestration Custom States

Sample that can be used to send custom state updates to the orchestrator.

The sample contains a catalog with an RPC client that sends custom mode updates,
the generated code and a rust file that shows how to create the client and send
new values for a custom mode. The service bundle must be authorized (in the
orchestrator proto configuration) to update the values for the custom mode.

For further information regarding custom modes, please visit our
[Orchestrator Documentation at the Partner's portal](https://docs.partner.android.com/automotive/sdv/core-areas/orchestrator#custom-modes).

## Usage

To run the sample, please make sure to first have an available cvd instance with
root access with:

```bash
cvd create
adb root && adb shell
```

### Usage #1

The sample can be started by running:

```bash
orch_custom_mode_sample
```

You will then be prompt to send the name of the custom mode and a new value for
it, separated by whitespaces. For example: `CHARGING ON`.

### Usage #2

Arguments (custom mode name and new value) can also be provided directly when
starting the sample, for example:

```bash
orch_custom_mode_sample CHARGING ON
```

After that, you will be prompt to send more custom modes with their values, as
in the [Usage #1 case](#usage-1).

## Configuring the sample to publish to other custom modes

If the service bundle is not allowed to publish to the custom mode, an error
will be returned. To authorize the bundle to publish to the desired mode, add an
entry in the orchestrator configuration for the bundle as follows (sample from
[orch_config.textproto](../config/orch_config.textproto)):

```textproto
instance: "sample-main"
service_bundle_name: "LifecycleCppSampleServiceBundle"
package_name: "com.sdv.google.sample.lifecycle.apex"
custom_mode: "CHARGING"
```

More details about the orchestrator configuration can be found in
[Orchestrator configuration README](../../../orchestration/distributed_config/README.md).
