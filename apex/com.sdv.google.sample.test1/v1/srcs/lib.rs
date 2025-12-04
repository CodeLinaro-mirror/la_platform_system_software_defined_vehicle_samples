// Copyright 2024 Google LLC

//! Example of a hello world service bundle to demonstrate APEX discovery (CUJ-APEX-001).

mod service;

use crate::service::HelloWorld;

sdv_lifecycle_client::register_service_bundle!(HelloWorld);
