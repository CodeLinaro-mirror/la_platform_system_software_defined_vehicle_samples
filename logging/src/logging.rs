// Copyright 2023 Google LLC

//! AAOS SDV Rust logging API sample.

use log::{debug, error, info, trace, warn};
use log_sdv_rust_lib_sample::log_message_from_rust_library;
use sdv_log::init_logger;

extern "C" {
    fn log_message_from_cpp_library();
}

fn call_with_side_effects() -> i32 {
    println!("Hello!");
    42
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    init_logger("logging_sdv_rust_sample")?;

    trace!("test {} log {}", "VERBOSE", call_with_side_effects());
    debug!("test {} log", "DEBUG");
    info!("test {} log", "INFO");
    warn!("test {} log", "WARNING");
    error!("test {} log", "ERROR");

    // SAFETY: This is safe regardless of whether logger has already
    // been initialized, as a default logger is installed prior to that.
    unsafe {
        log_message_from_cpp_library();
    }
    log_message_from_rust_library();

    // panic!() messages are also redirected to logcat

    panic!("test {} log", "FATAL");
}
