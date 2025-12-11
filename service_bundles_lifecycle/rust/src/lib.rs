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
//!
//!
//! Developers should implement [sdv_lifecycle_client::service_bundle::ServiceBundle] trait and register
//! it by calling a [sdv_lifecycle_client::register_service_bundle] macro. This macro generates C API that is
//! later called when this shared library is dynamically loaded.

/// Module that exports service bundle implementation.
pub mod service;
