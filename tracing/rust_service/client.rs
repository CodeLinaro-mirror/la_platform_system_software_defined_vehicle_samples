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

//! Tracing instrumentation sample service client.

use std::time::{Duration, Instant};

use android_sdv_samples_tracing::aidl::android::sdv::samples::tracing::ITracingSampleService::ITracingSampleService;
use log::info;
use sdv_log::init_logger;
use tracing::info_span;

fn main() {
    init_logger("tracing-sample-rust-client").expect("Failed to initialize logger");

    // Initialize the subscriber, panic if it fails.
    sdv_tracing::init_tracing();

    // `info_span!` constructs a span with INFO verbosity level.
    // Tracing spans are represented as slices in Perfetto.
    // `entered()` constructs a span that is entered and returns a span with a guard that would exit
    // the span when dropped.
    // https://docs.rs/tracing/latest/tracing/#spans
    let service_search_span = info_span!("Search for service").entered();

    let service = binder::get_interface::<dyn ITracingSampleService>("tracing-sample-service")
        .expect("Service not found");

    // `exit()` would exit the span, and return the underlying span object.
    service_search_span.exit();

    let run_duration = Duration::from_secs(10);
    info!("Running for {} sec", run_duration.as_secs());

    // Tracing events are represented as instant events in Perfetto and drawn as markers on the track.
    // Events and spans may record fields - they will be appended to the Perfetto event string.
    // https://docs.rs/tracing/latest/tracing/#events
    tracing::info!(duration_seconds = run_duration.as_secs(), "Running");

    let now = Instant::now();
    while now.elapsed() < run_duration {
        let _call_span = info_span!("Call iteration").entered();

        // We use inner scopes here for tracing events for calls.
        {
            info!("Call doBusyWork");
            let _work_span = info_span!("Call doBusyWork").entered();
            service.doBusyWork(500).expect("Call failed");
        }

        {
            info!("Call eatMemory");
            let _mem_span = info_span!("Call eatMemory").entered();
            service.eatMemory(5 * 1024 * 1024).expect("Call failed");
        }
    }

    info!("Exiting");

    tracing::info!("Exiting");
}
