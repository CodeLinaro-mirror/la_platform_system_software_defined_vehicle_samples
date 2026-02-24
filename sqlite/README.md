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

# SDV SQLite sample

A sample about using SQLite for storing data in Service Bundles implemented in
Rust and C++.

## Usage

1.  Restart `adbd` with root permissions, if you haven't already, to be able to
    use the `sdv_service_bundle` tool.

    ```bash
    adb root
    ```

2.  Start the Rust SQLite sample Service Bundle

    ```bash
    adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.sqlite.SQliteRustSampleServiceBundle/instance-1
    ```

3.  Observe the logs in logcat:

    ```bash
    adb logcat -s com_android_sdv_sample_sqlite_SQliteRustSampleServiceBundle_instance-1 -d
    ```

    Output:

    ```
    I com_android_sdv_sample_sqlite_SQliteRustSampleServiceBundle_instance-1: sqlite_rust_sample_service_bundle::sqlite_sample_service_bundle: Creating or opening database at "/data/service_bundle_data/com.android.sdv.sample.sqlite/SQliteRustSampleServiceBundle/sqlite.db"...
    I com_android_sdv_sample_sqlite_SQliteRustSampleServiceBundle_instance-1: sqlite_rust_sample_service_bundle::sqlite_sample_service_bundle: Users stored in the database: [User { id: 1, name: "Monsieur Durand" }, User { id: 2, name: "Erika Mustermann" }, User { id: 3, name: "John Doe" }]
    ```

4.  Start the C++ SQLite sample Service Bundle

    ```bash
    adb shell sdv_service_bundle start local-vm:com.android.sdv.sample.sqlite.SQliteCppSampleServiceBundle/instance-1
    ```

5.  Observe the logs in logcat:

    ```bash
    adb logcat -s com_android_sdv_sample_sqlite_SQliteCppSampleServiceBundle_instance-1 -d
    ```

    Output:

    ```
    I com_android_sdv_sample_sqlite_SQliteCppSampleServiceBundle_instance-1: SQLiteSampleServiceBundle - creating or opening database
    I com_android_sdv_sample_sqlite_SQliteCppSampleServiceBundle_instance-1: user ID: 1, user name: Monsieur Durand
    I com_android_sdv_sample_sqlite_SQliteCppSampleServiceBundle_instance-1: user ID: 2, user name: Erika Mustermann
    I com_android_sdv_sample_sqlite_SQliteCppSampleServiceBundle_instance-1: user ID: 3, user name: John Doe
    ```
