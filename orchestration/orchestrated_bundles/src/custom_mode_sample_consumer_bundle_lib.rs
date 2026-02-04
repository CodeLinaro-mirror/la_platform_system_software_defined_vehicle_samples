/*
 * Copyright (C) 2026 The Android Open Source Project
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
//! sample service bundle, which logs its lifecycle. Its lifecycle is controlled by a custom mode,
//! see the corresponding orchestration config file.

use log::info;

// Register the new service bundle.
sdv::lifecycle::register_service_bundle!(OrchestratedServiceBundle);

/// bundle struct
pub struct OrchestratedServiceBundle {
    _context: ContextRef,
}

impl ServiceBundle for OrchestratedServiceBundle {
    /// Creates a new instance of the OrchestratedServiceBundle.
    /// Called when service bundle is created by the system.
    ///
    /// Context object is provided as a parameter that gives access to the
    /// communication stack APIs.
    fn new(_context: ContextRef) -> OrchestratedServiceBundle {
        // Memory allocations and static data loading should be done as
        // part of this method.
        //
        // Loading of the dynamic resources (sockets, files, etc)
        // is strongly discouraged due to possible Suspend-to-RAM scenario.

        // The dynamic data can be loaded in the [Self::on_start()] method.
        OrchestratedServiceBundle { _context }
    }

    /// Called when the service bundle is started by the system.
    fn on_start(&mut self) {
        info!("consumer bundle, on_start. See ochestration config file, this bundle is conditionally started by a custom mode being in a certain state.");
    }

    /// Called when the service bundle is stopped by the system in preparation
    /// for shutdown or suspend to RAM/Disc.
    fn on_stop(&mut self) {
        // Stop phase requires the service bundle to delete the dynamic resources
        // (sockets, files, etc) that were previously allocated in the [Self::on_start()] method.
        info!("consumer bundle, on_stop");
    }
}

/// Called when the service bundle is destroyed by the system.
impl Drop for OrchestratedServiceBundle {
    fn drop(&mut self) {
        // Static resources deallocation needs to be implemented in the drop method.
    }
}
