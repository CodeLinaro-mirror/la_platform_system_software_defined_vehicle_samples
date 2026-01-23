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

# Instructions to run this example

```bash
# Startup IVI SDV target
lunch sdv_ivi_cf-trunk_staging-userdebug
cvd start

# Change to root on device
adb root

# Start Telemtry Service on IVI
adb shell sdv_ivi_telemetry_service_agent
# Start Service that serves as Sample Java Publisher on IVI
adb shell am startservice -n google.sdv.telemetry.java.JavaSampleIviPublisher/.JavaSampleIviPublisher

# Push Configuration and run sample client
adb push telemetry/client/sample_protos/error_publisher.txtpb /tmp/
adb shell telemetry_rust_c_client --write-reports-to=/tmp/ /tmp/error_publisher.txtpb
```

## Running Sample on product partition
If you want to run the sample that runs on the product partition, run instead:

```bash
adb shell am startservice -n google.sdv.telemetry.java.JavaSampleIviPublisherProd/.JavaSampleIviPublisherProd
```

Note: You cannot run both services at the same time. To stop the services run the following commands:

```bash
# Stop Sample publisher on vendor partition
adb shell am stopservice -n google.sdv.telemetry.java.JavaSampleIviPublisher/.JavaSampleIviPublisher

# Stop Sample publisher on product partition
adb shell am stopservice -n google.sdv.telemetry.java.JavaSampleIviPublisherProd/.JavaSampleIviPublisherProd
```

## Helpful Logging

To analyze logs to evaluate adding, activation and report generation from metrics configuration, you can run in a separate terminal:

```bash
adb logcat | grep Telemetry
```

To see logs from the sample publisher, use:

```bash
adb logcat | grep JavaSampleIviPublisher
```
