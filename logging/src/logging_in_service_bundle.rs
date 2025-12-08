// Copyright 2025 Google LLC

//! Implementation of an SDV sample Service Bundle to demonstrate logging.

use log::{debug, info};

extern "C" {
    fn log_message_from_cpp_library();
}

/// A sample SDV Service Bundle struct.
#[derive(Default)]
pub struct LoggingServiceBundle {}

// Registers the new service bundle with lifecycle manager.
// Logger initialization is done within the macro on Service Bundle creation.
// The log tag is derived from Service Bundle FQIN and will be
// `com_sdv_google_sample_logging_LoggingSampleServiceBundle_instance`.
sdv_lifecycle_client::register_service_bundle!(LoggingServiceBundle);

impl ServiceBundle for LoggingServiceBundle {
    /// Creates a new instance of the service bundle.
    fn new(_context: ContextRef) -> LoggingServiceBundle {
        info!("Logging sample service bundle successfully created!");
        LoggingServiceBundle {}
    }

    fn on_start(&mut self) {
        info!("Logging sample service bundle successfully started!");
        // SAFETY: This is safe regardless of whether logger has already
        // been initialized, as a default logger is installed prior to that.
        unsafe {
            log_message_from_cpp_library();
        }
    }

    fn on_stop(&mut self) {
        info!("Logging sample service bundle successfully stopped!");
    }
}

impl Drop for LoggingServiceBundle {
    fn drop(&mut self) {
        debug!("Logging sample service bundle successfully dropped!");
    }
}
