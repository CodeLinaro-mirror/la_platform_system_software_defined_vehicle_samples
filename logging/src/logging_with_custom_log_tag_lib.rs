// Copyright 2025 Google LLC

//! Library of an SDV sample Service Bundle to demonstrate logging with
//! custom log tag configured in Service Bundle metadata.

mod logging_with_custom_log_tag;

use logging_with_custom_log_tag::LoggingWithCustomLogTag;

// Registers the new service bundle with lifecycle manager.
// Logger initialization is done within the macro on Service Bundle creation.
// The log tag is read from the `sdv_service_bundles_manifest.textproto`.
sdv_lifecycle_client::register_service_bundle!(LoggingWithCustomLogTag);
