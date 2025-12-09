// Copyright 2025 Google LLC

//! Performance service bundle focusing on time analysis of proto encode/decode.

mod proto_encode_decode;

use crate::proto_encode_decode::PerformanceServiceBundle;
use sdv_lifecycle_client::register_service_bundle;

// Registers service bundle to receive lifecycle events.
register_service_bundle!(PerformanceServiceBundle);
