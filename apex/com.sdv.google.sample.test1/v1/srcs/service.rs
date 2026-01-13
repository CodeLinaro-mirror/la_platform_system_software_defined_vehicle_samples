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

/// Implementation of a hello world service bundle to demonstrate APEX discovery (CUJ-APEX-001).
#[derive(Default)]
pub struct HelloWorld {}

impl ServiceBundle for HelloWorld {
    /// Creates new instance of the service bundle.
    fn new(_context: ContextRef) -> HelloWorld {
        HelloWorld {}
    }

    fn on_start(&mut self) {
        info!("Hello World!");
    }

    fn on_stop(&mut self) {
        println!("Bye World!");
    }
}

impl Drop for HelloWorld {
    fn drop(&mut self) {
        println!("Farewell World!");
    }
}
