// Copyright 2024 Google LLC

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
