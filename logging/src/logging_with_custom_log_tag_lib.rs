// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

//! Library of an SDV sample Service Bundle to demonstrate logging with
//! custom log tag configured in Service Bundle metadata.

mod logging_with_custom_log_tag;

use logging_with_custom_log_tag::LoggingWithCustomLogTag;

// Registers the new service bundle with lifecycle manager.
// Logger initialization is done within the macro on Service Bundle creation.
// The log tag is read from the `sdv_service_bundles_manifest.textproto`.
sdv_lifecycle_client::register_service_bundle!(LoggingWithCustomLogTag);
