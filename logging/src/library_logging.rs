// Copyright 2023 Google LLC

//! SDV logging sample for Rust.

use log::{debug, error, info, trace, warn};

/// A library function that logs a message.
pub fn log_message_from_rust_library() {
    trace!("VERBOSE log from Rust library");
    debug!("DEBUG log from Rust library");
    info!("INFO log from Rust library");
    warn!("WARNING log from Rust library");
    error!("ERROR log from Rust library");
}
