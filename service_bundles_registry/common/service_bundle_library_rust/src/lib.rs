/*
 * Copyright (C) 2024 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
//! Sample of a service bundle shared library written in Rust.

use log::debug;
use sdv_lifecycle_client::register_service_bundle;

// Registers service bundle to receive lifecycle events.
register_service_bundle!(SBRSampleServiceBundle);

/// Sample service bundle shared library.
pub struct SBRSampleServiceBundle {
    _context: ContextRef,
}

impl ServiceBundle for SBRSampleServiceBundle {
    /// Creates a new instance of the service bundle.
    fn new(_context: ContextRef) -> Self {
        debug!("SBRSampleServiceBundle::new() called");
        Self { _context }
    }

    fn on_start(&mut self) {
        debug!("SBRSampleServiceBundle::on_start() called");
    }

    fn on_stop(&mut self) {
        debug!("SBRSampleServiceBundle::on_stop() called");
    }
}

impl Drop for SBRSampleServiceBundle {
    fn drop(&mut self) {
        debug!("SBRSampleServiceBundle::drop() called");
    }
}
