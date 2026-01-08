/*
 * Copyright (C) 2024 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

//! Example of the service bundle shared library written in Rust.
//! This library defines multiple service bundles per single library.
//! Packaging multiple bundles in a single library maybe beneficial
//! to reduce the library size when the static linking is used and
//! may improve library loading size.
//!
//!
//! Developers should implement [sdv_lifecycle_client::service_bundle::ServiceBundle] trait and register
//! it by calling a [sdv_lifecycle_client::register_service_bundles] macro. This macro generates C API that is
//! later called when this shared library is dynamically loaded.

use lifecycle_rust_service_bundle_test::test_service::TestServiceBundle;
use oem_service_bundle_rust_sample::service::MyServiceBundle;
use sdv_lifecycle_client::register_service_bundles;

// Registers multiple service bundles to receive lifecycle events.
register_service_bundles!(
    ("LifecycleRustTestServiceBundle", TestServiceBundle),
    ("LifecycleRustSampleServiceBundle", MyServiceBundle)
);
