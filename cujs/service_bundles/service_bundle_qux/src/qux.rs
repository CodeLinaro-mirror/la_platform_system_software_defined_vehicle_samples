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
//! Service Bundle Qux.

use futures::StreamExt;
use log::{debug, error, info, trace, warn};
use std::sync::Arc;
use std::thread::JoinHandle;
use tokio_util::sync::CancellationToken;

// Utilities.
use sample::message_formatter_ext::MessageFormatterExt;
use sample::service_bundle_configuration::{
    create_load, get_communication_interval_or_default, get_publications_amount_per_interval,
};

// SDV libraries.
use sdv::mw::{Publisher, SdvComms, SubscribeOptions};
use sdv::status::{SdvStatus, SdvStatusCode};

// Generated code and libraries.
use cuj_sample_catalog_proto::foo_message::FooMessage;
use cuj_sample_catalog_proto::qux_message::QuxMessage;
use sdv_mw_rs_com_android_sdv_sample_qux_service_bundle_qux::publisher::Variant as MwPublisherVariant;
use sdv_mw_rs_com_android_sdv_sample_qux_service_bundle_qux::subscriber::Variant as MwSubscriberVariant;
use sdv_mw_rs_com_android_sdv_sample_qux_service_bundle_qux::ServiceBundleQux as MwServiceBundleQux;

// System property name for publication interval in ms.
const SYS_PROP_INTERVAL: &str = "persist.com.android.sdv.sample.qux.pub_interval_ms";
// Default publishing interval in ms.
const DEFAULT_PUB_INTERVAL_MS: u32 = 3_000;
// System property name for publication amount per interval.
const SYS_PROP_PUB_AMOUNT_PER_INTERVAL: &str = "persist.com.android.sdv.sample.qux.pub_amount";
// System property name for publication message load size.
const SYS_PROP_LOAD_SIZE: &str = "persist.com.android.sdv.sample.qux.load_size";
// System property name for value used to fill the load of PubSub messages.
const SYS_PROP_PAYLOAD_FILLING_VALUE: &str =
    "persist.com.android.sdv.sample.qux.payload_filling_value";

/// Service bundle Qux.
pub struct ServiceBundleQux {
    // Entry point for comm stack APIs.
    context: ContextRef,
    // Used to shutdown a runtime after on_stop request
    cancellation_token: Option<CancellationToken>,
    // Execution thread to get results when the bundle is stopped.
    execution_thread: Option<JoinHandle<()>>,
}

// Register the new service bundle.
sdv::lifecycle::register_service_bundle!(ServiceBundleQux);

impl ServiceBundle for ServiceBundleQux {
    /// Creates a new instance of the ServiceBundleQux.
    /// Called when service bundle is created by the system.
    ///
    /// Context object is provided as a parameter that gives access to the
    /// communication stack APIs.
    fn new(context: ContextRef) -> Self {
        // Memory allocations and static data loading should be done as
        // part of this method.
        //
        // Loading of the dynamic resources (sockets, files, etc)
        // is strongly discouraged due to possible Suspend-to-RAM scenario.
        //
        // The dynamic data can be loaded in the [Self::on_start()] method.
        debug!("Creating {}.", context.get_self_fqin());
        Self { context, cancellation_token: None, execution_thread: None }
    }

    /// Called when the service bundle is started by the system.
    fn on_start(&mut self) {
        // Dynamic resources(sockets, files, etc) should be allocated during this call.
        debug!("Starting {}.", self.context.get_self_fqin());
        // Spawn new execution thread to avoid blocking the `on_start` method.
        // New thread creates tokio runtime and starts MW and Comm Stack.
        let new_thread = spawn_execution_thread(self.create_cancellation_token(), self.context);
        self.execution_thread = Some(new_thread);
    }

    /// Called when the service bundle is stopped by the system in preparation
    /// for shutdown or suspend to RAM/Disc.
    fn on_stop(&mut self) {
        // Stop phase requires the service bundle to delete the dynamic resources
        // (sockets, files, etc) that were previously allocated in the [Self::on_start()] method.
        debug!("Stopping {}.", self.context.get_self_fqin());
        // Trigger cancellation token to exit Tokio runtime execution and drop it.
        if let Some(cancellation_token) = self.cancellation_token.as_mut() {
            cancellation_token.cancel();
            self.cancellation_token = None;
        } else {
            warn!("Cancellation token must have been created on_start.");
        }
        trace!("Joining execution thread {:#?}.", self.execution_thread);
        // TODO (b/392541025): Add waiting timeout to avoid JoinHandle::join be blocked.
        let result = self.execution_thread.take().map(JoinHandle::join);
        trace!("Joined execution thread with {result:?}.");
    }
}

/// Called when the service bundle is destroyed by the system.
impl Drop for ServiceBundleQux {
    fn drop(&mut self) {
        // Static resources deallocation needs to be implemented in the drop method.
        debug!("Drop {}.", self.context.get_self_fqin());
    }
}

impl ServiceBundleQux {
    fn create_cancellation_token(&mut self) -> CancellationToken {
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        cancellation_token
    }
}

fn spawn_execution_thread(
    cancellation_token: CancellationToken,
    context: ContextRef,
) -> std::thread::JoinHandle<()> {
    let Ok(runtime) =
        tokio::runtime::Builder::new_current_thread().enable_time().enable_io().build()
    else {
        panic!("Failed to start the tokio runtime!");
    };
    std::thread::spawn(move || {
        // Due to async nature of MW/Comms APIs we have
        // to execute a service bundle inside a runtime (Tokio).
        runtime.block_on(async move {
            debug!("Starting {} execution loop", context.get_self_fqin());
            // Create a middleware generated service bundle object.
            let mw_service_bundle_qux =
                match MwServiceBundleQux::new(Arc::new(SdvComms{context})).await {
                    Ok(service) => service,
                    Err(e) => panic!("Unable to create Middleware ServiceBundleQux: {e}"),
                };
            // Call `qux_main` which contains a business logic.
            // The function is not supposed to return.
            // The execution must be halted only by `on_stop` request coming from the
            // lifecycle manager.
            let res = tokio::select! {
                res = qux_main(mw_service_bundle_qux) => res,
                () = cancellation_token.cancelled() => Err(SdvStatus::new(SdvStatusCode::Cancelled)),
            };
            debug!("Stopped {} execution loop with result: {res:?}.", context.get_self_fqin());
        });
        // Dropping tokio runtime immediately stops all the execution of a business logic
        // and gracefully free all the allocated resources.
        // Discovering of service units offered by this service bundle are no longer possible.
        //
        // This does not stop a thread created with `tokio::spawn_blocking` or `std::thread::spawn`.
        // The created execution thread will be joined in `onStop` method.
        drop(runtime);
    })
}

// 'qux_main' is supposed to serve as an entry point for all the business logic of a service.
async fn qux_main(mut mw_service_bundle: MwServiceBundleQux) -> sdv::status::SdvResult<()> {
    let mut futures_join_set = tokio::task::JoinSet::new();
    // -- Publication of QuxMessage --
    // Take ownership of publications from service bundle and put them in an array.
    let publishers: Vec<Publisher<QuxMessage>> = MwPublisherVariant::<QuxMessage>::ALL_VARIANTS
        .iter()
        .map(|v| mw_service_bundle.take_publisher(*v).expect("Must not be taken"))
        .collect();
    futures_join_set.spawn(publish_qux(publishers));

    // -- Subscription for all FooMessage variant -- .
    let variants = MwSubscriberVariant::<FooMessage>::ALL_VARIANTS;
    // Create a vector of futures for every variant of a message.
    for variant in variants {
        wait_for_publisher_to_be_available(&mut mw_service_bundle, variant).await;
        match mw_service_bundle
            .create_observer(variant, &sdv::mw::SubscribeOptions::default())
            .await
        {
            Ok(sub) => {
                // Monitor any subscription event.
                futures_join_set.spawn(monitor_topic(sub));
            }
            Err(e) => {
                error!("Unable to create observer for variant {variant:#?}: {e}");
            }
        };
    }
    debug!("Publications observer started");

    let mut main_result = Ok(());
    while let Some(result) = futures_join_set.join_next().await {
        // One of the futures has completed which indicates an abnormal behavior.
        // Initiating a resubscription could be performed at such a case.
        warn!("{result:?}");
        // Save the 1st detected error as SdvStatus.
        main_result = main_result.and(
            result.map_err(|join_error| SdvStatus::with_cause(SdvStatusCode::Unknown, join_error)),
        );
    }
    main_result
}

// Start publishing messages.
async fn publish_qux(publishers: Vec<sdv::mw::Publisher<QuxMessage>>) {
    let mut interval =
        get_communication_interval_or_default(SYS_PROP_INTERVAL, DEFAULT_PUB_INTERVAL_MS);
    let amount_per_interval =
        get_publications_amount_per_interval(SYS_PROP_PUB_AMOUNT_PER_INTERVAL);
    let load = create_load(SYS_PROP_PAYLOAD_FILLING_VALUE, SYS_PROP_LOAD_SIZE);
    let message = QuxMessage { value: "42".into(), load, ..Default::default() };
    debug!(
        "Set up to send every {:?} x{amount_per_interval} QuxMessage(s) {:?}.",
        interval.period(),
        message.display()
    );
    loop {
        interval.tick().await;
        for _ in 0..amount_per_interval {
            for publisher in &publishers {
                match publisher.publish(&message) {
                    Ok(_) => info!("Sent {:?}", message.display()),
                    Err(e) => warn!("Error while sending the QuxMessage: {e:?}"),
                };
            }
        }
    }
}

// Waits for the `variant` to become available on this or cross-VM.
async fn wait_for_publisher_to_be_available(
    service_bundle: &mut MwServiceBundleQux,
    variant: &MwSubscriberVariant<FooMessage>,
) {
    let mut registration_event_stream = service_bundle
        .create_registration_event_stream(variant, &SubscribeOptions::default())
        .await
        .expect("unable to generate a registration event");
    debug!("Waiting for publisher {variant:#?}");
    loop {
        match registration_event_stream.next().await {
            Some(sdv::mw::Availability::Available) => break, // Subscription topic registered.
            Some(sdv::mw::Availability::Unavailable) => {}   // Topic unregistered (ignore for now).
            None => {}                                       // Stream termination (ignore for now).
        }
    }
    debug!("Publisher found");
}

async fn monitor_topic(
    mut subscription: std::pin::Pin<
        Box<dyn futures::stream::Stream<Item = sdv::status::SdvResult<Vec<FooMessage>>> + Send>,
    >,
) {
    let mut messages_received: usize = 0;
    let mut errors_detected: usize = 0;
    // Reading incoming messages and logging them.
    while let Some(messages) = subscription.next().await {
        match messages {
            Ok(messages) => {
                messages_received = messages_received.saturating_add(messages.len());
                info!(
                    "Received in total {messages_received} messages, {errors_detected} errors detected. The latest received {}",
                    messages.as_slice().display()
                );
            }
            Err(e) => {
                errors_detected = errors_detected.saturating_add(1);
                warn!("Detected {errors_detected} errors, received in total {messages_received} messages: {e}");
            }
        }
    }
}
