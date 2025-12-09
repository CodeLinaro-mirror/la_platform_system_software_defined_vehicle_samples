// Copyright 2023 Google LLC

//! AAOS SDV Rust logging API sample.

use log::{debug, error, info, trace, warn};
use sdv_log::init_logger;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    init_logger("compile_time_log_filtering_rust_sample")?;

    // To adjust the compile-time log level, the binary or shared library
    // must depend on a specific variant of liblog_rust, for example:
    // liblog_rust_max_level_info or liblog_rust_max_level_off.
    // See the Soong module definition in Android.bp file for details.

    trace!("test VERBOSE log");
    debug!("test DEBUG log");
    info!("test INFO log");
    warn!("test WARNING log");
    error!("test ERROR log");

    // panic!() messages are also redirected to logcat, and can't be filtered out.

    Ok(())
}
