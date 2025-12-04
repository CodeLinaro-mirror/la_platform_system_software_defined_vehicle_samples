// Copyright 2024 Google LLC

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
