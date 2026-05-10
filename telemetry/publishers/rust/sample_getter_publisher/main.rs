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

//! Binary for testing getter configurable publishers.

mod random_integer_publisher;

use log::info;
use sdv_telemetry_sdk_configurable_publisher_registry::Registry;
use sdv_telemetry_utils::logging;
use tokio::time::sleep;
use tokio::time::Duration;

use crate::random_integer_publisher::RandomIntegerPublisher;

const LOG_TAG: &str = logging::validated_log_tag("TelemetrySamplGetterPub");

#[tokio::main]
async fn main() -> binder::Result<()> {
    logging::init_logger_for_samples_or_tests(LOG_TAG);

    info!("Starting thread pool");
    binder::ProcessState::start_thread_pool();

    let mut registry = Registry::new()?;

    info!("Creating publisher");
    let publisher = RandomIntegerPublisher::new();

    publisher.start_publishing();

    info!("Registering publisher");
    registry.register(publisher)?;

    // Sleep forever.
    sleep(Duration::MAX).await;

    Ok(())
}
