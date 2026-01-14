// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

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
