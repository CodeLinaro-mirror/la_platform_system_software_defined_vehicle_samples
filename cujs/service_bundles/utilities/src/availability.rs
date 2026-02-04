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

/// Monitors the availability of a publisher for a specific variant.
///
/// When the publisher becomes available, it creates a "listener" (e.g., a subscriber or observer)
/// and spawns a monitoring task. If the publisher becomes unavailable, the monitoring task is
/// aborted. This cycle repeats as the publisher's availability changes.
///
/// # Arguments
///
/// * `$bundle_mutex`: An `Arc<Mutex<T>>` where `T` is the middleware service bundle.
/// * `$variant`: A reference to the publisher variant to monitor.
/// * `$subscribe_options`: The `SubscribeOptions` to use for creating the registration stream and the listener.
/// * `$create_listener_fn`: The identifier of the method on the service bundle to create the listener (e.g., `create_subscriber`, `create_observer`).
/// * `$monitor_task_fn`: The identifier of the async function to spawn as the monitoring task. This function must accept the created listener as its only argument.
#[macro_export]
macro_rules! monitor_publisher_availability {
    (
        $bundle_mutex:expr,
        $variant:expr,
        $subscribe_options:expr,
        $create_listener_fn:ident,
        $monitor_task_fn:ident
    ) => {
        async move {
            // The types can be complex, so let the compiler infer them.
            let bundle_mutex = $bundle_mutex;
            let variant = $variant;
            let subscribe_options = $subscribe_options;

            let mut registration_event_stream = {
                let mut bundle_guard = bundle_mutex.lock().await;
                bundle_guard
                    .create_registration_event_stream(variant, subscribe_options)
                    .await
                    .expect("unable to generate a registration event")
            };

            ::log::info!("Monitoring availability for publisher {variant:#?}");
            let mut monitor_task_handle: Option<::tokio::task::JoinHandle<()>> = None;

            loop {
                match ::futures::StreamExt::next(&mut registration_event_stream).await {
                    Some(::sdv::mw::Availability::Available) => {
                        ::log::info!("Publisher for {variant:#?} became Available.");
                        if let Some(handle) = monitor_task_handle.take() {
                            ::log::debug!("Aborting previous monitor task for {variant:#?}.");
                            handle.abort();
                        }

                        let listener_result = {
                            let mut bundle_guard = bundle_mutex.lock().await;
                            bundle_guard.$create_listener_fn(variant, subscribe_options).await
                        };

                        match listener_result {
                            Ok(listener) => {
                                ::log::info!("Successfully created listener for {variant:#?}. Spawning new monitor task.");
                                monitor_task_handle =
                                    Some(::tokio::spawn($monitor_task_fn(listener)));
                            }
                            Err(e) => {
                                ::log::error!("Failed to create listener for {variant:#?} after availability: {e}. Will retry on next 'Available' event.");
                            }
                        }
                    }
                    Some(::sdv::mw::Availability::Unavailable) => {
                        ::log::info!("Publisher for {variant:#?} became Unavailable.");
                        if let Some(handle) = monitor_task_handle.take() {
                            ::log::debug!("Aborting monitor task for {variant:#?} due to unavailability.");
                            handle.abort();
                        }
                    }
                    None => {
                        ::log::warn!("Registration event stream for {variant:#?} terminated. Stopping monitoring for this variant.");
                        if let Some(handle) = monitor_task_handle.take() {
                            handle.abort();
                        }
                        break;
                    }
                }
            }
        }
    };
}
