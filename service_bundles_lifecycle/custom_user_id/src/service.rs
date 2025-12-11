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

use log::info;
use nix::unistd::Uid;
use sdv_comms::ContextRef;
use sdv_lifecycle_client::service_bundle::ServiceBundle;

/// Expected user id of the current service bundle.
/// Corresponds to the user id manually created in the init script.
const EXPECTED_USER_ID: u32 = 7050;

/// Sample service bundle that verifies user id.
pub struct CustomUserIdServiceBundle {
    _context: ContextRef,
}

impl ServiceBundle for CustomUserIdServiceBundle {
    fn new(_context: ContextRef) -> CustomUserIdServiceBundle {
        let uid = Uid::current();
        info!("Current process user id {uid}. Expected user id to be {EXPECTED_USER_ID}");

        CustomUserIdServiceBundle { _context }
    }

    fn on_start(&mut self) {
        // not needed
    }

    fn on_stop(&mut self) {
        // not needed
    }
}
