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
//! Shared library implementing utility methods.

use futures::StreamExt;
use log::debug;
use sdv::mw::{clientlib, Availability, Communicate, SubscribeOptions};

/// Waits until a publisher for the given `channel` becomes available.
///
/// This function creates a registration event stream and waits for the first
/// `Availability::Available` event, indicating that a publisher is ready.
/// It can be used to synchronize a subscriber with a publisher, ensuring
/// the publisher is active before attempting to subscribe.
///
/// # Arguments
/// * `comms` - A reference to the `Communicate` trait object for middleware communication.
/// * `channel` - The subscription channel to wait for.
pub async fn wait_for_publisher_to_be_available<C: clientlib::subscriber::Channel>(
    comms: &dyn Communicate,
    channel: &C,
) {
    debug!("Waiting for publisher {channel:#?}");
    let mut event_stream =
        clientlib::create_registration_event_stream(comms, channel, &SubscribeOptions::default())
            .await
            .expect("unable to generate a registration event");

    loop {
        debug!("Waiting for publisher loop.");
        match event_stream.next().await {
            Some(Availability::Available) => break, // Subscription topic registered.
            Some(Availability::Unavailable) => {
                debug!("Still waiting for publisher...");
            } // Topic unregistered (ignore for now).
            None => {
                debug!("Stream terminated.");
            } // Stream termination (ignore for now).
        }
    }
    debug!("Publisher found");
}
