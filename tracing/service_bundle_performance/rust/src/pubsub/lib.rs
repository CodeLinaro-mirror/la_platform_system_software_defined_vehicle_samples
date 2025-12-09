// Copyright 2025 Google LLC

//! Performance service bundle focusing on time analysis of DT's pub/sub.

mod pubsub;

use crate::pubsub::PubsubServiceBundle;
use sdv_lifecycle_client::register_service_bundle;

register_service_bundle!(PubsubServiceBundle);
