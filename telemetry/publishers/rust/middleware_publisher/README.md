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

# Publisher using SDV Middleware

## Code Generation

```shell
mm vsidlc && vsidlc --catalog-path ./catalog/ --output-path . --genrule
```

## Running

Publisher:

```shell
adb shell telemetry_sample_middleware_publisher
```

Logs:

```shell
adb logcat '*:S' TelemetryMddlWrPub:V
```
