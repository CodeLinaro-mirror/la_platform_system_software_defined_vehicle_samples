// Copyright 2025 Google LLC

//! Implementation of an SDV sample Service Bundle to demonstrate logging with
//! custom log tag configured in Service Bundle metadata.

use crate::{ContextRef, ServiceBundle};
use log::info;

extern "C" {
    fn log_message_from_cpp_library();
}

/// A sample SDV Service Bundle struct.
#[derive(Default)]
pub struct LoggingWithCustomLogTag {}

impl ServiceBundle for LoggingWithCustomLogTag {
    /// Creates a new instance of the service bundle.
    fn new(_context: ContextRef) -> LoggingWithCustomLogTag {
        info!("Logging with custom log tag sample service bundle successfully created!");
        LoggingWithCustomLogTag {}
    }

    fn on_start(&mut self) {
        info!("Logging with custom log tag sample service bundle successfully started!");
        // SAFETY: This is safe regardless of whether logger has already
        // been initialized, as a default logger is installed prior to that.
        unsafe {
            log_message_from_cpp_library();
        }
    }

    fn on_stop(&mut self) {
        info!("Logging with custom log tag sample service bundle successfully stopped!");
    }
}
