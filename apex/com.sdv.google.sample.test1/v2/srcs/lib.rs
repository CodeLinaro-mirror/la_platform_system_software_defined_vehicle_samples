// Copyright 2024 Google LLC

//! Example of a new version of hello world service bundle to demonstrate APEX update (CUJ-APEX-003/004).

mod service_v2;

use crate::service_v2::HelloWorldV2;

sdv_lifecycle_client::register_service_bundle!(HelloWorldV2);
