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

use log::info;
use sdv_comms::ContextRef;
use sdv_lifecycle_client::service_bundle::ServiceBundle;

/// Implementation of a new version of hello world service bundle to demonstrate APEX update (CUJ-APEX-003/004).
#[derive(Default)]
pub struct HelloWorldV2 {}

impl ServiceBundle for HelloWorldV2 {
    /// Creates new instance of the service bundle.
    fn new(_context: ContextRef) -> HelloWorldV2 {
        HelloWorldV2 {}
    }

    fn on_start(&mut self) {
        info!("Hello World 2!");
    }

    fn on_stop(&mut self) {
        println!("Bye World 2!");
    }
}

impl Drop for HelloWorldV2 {
    fn drop(&mut self) {
        println!("Farewell World 2!");
    }
}
