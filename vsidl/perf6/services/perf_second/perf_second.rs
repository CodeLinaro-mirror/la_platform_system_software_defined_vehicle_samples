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

//! Shared library implementing 'PerfSecond' service bundle logic.

use futures::StreamExt;
use log::{debug, error, info, warn};
use sdv::mw::SdvComms;
use sdv_mw_rs_com_android_sdv_sample_perf6_perf_second::PerfSecond;
use sdv_proto_test_messages::repeated_nested_test_message::RepeatedNestedTestMessageMultiPub;
use std::sync::Arc;
use tokio_util::sync::CancellationToken;

sdv::lifecycle::register_service_bundle!(PerfSecondServiceBundle);

struct PerfSecondServiceBundle {
    // Used to shutdown a runtime after on_stop request
    cancellation_token: Option<CancellationToken>,
    // Entry point for comm stack APIs
    context: sdv::comms::ContextRef,
}

impl ServiceBundle for PerfSecondServiceBundle {
    // Called once with the process creation
    fn new(context: sdv::comms::ContextRef) -> PerfSecondServiceBundle {
        if let Err(err) = sdv::tracing::try_init_tracing() {
            warn!("Failed to init service bundles tracing: {err}");
        }
        PerfSecondServiceBundle { cancellation_token: None, context }
    }

    // Called on request to start a service bundle
    fn on_start(&mut self) {
        debug!("on_start called for service bundle...");
        let context = self.context;
        // Create a cancellation token and pass it down the thread to a runtime
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        let Ok(runtime) = tokio::runtime::Builder::new_current_thread().enable_time().build()
        else {
            panic!("Failed to start the runtime!");
        };
        // Since we must not block the current thread - we spawn our own and detach it
        debug!("spawning thread for service bundle...");
        let _ = std::thread::spawn(move || {
            // Due to async nature of MW/Comms APIs we have to execute a service bundle inside
            // a runtime (Tokio)
            runtime.block_on(async move {
                // Create a middleware generated service bundle object
                debug!("Creating service bundle...");
                let service_bundle =
                    match PerfSecond::new(Arc::new(SdvComms{context})).await {
                        Ok(service) => service,
                        Err(e) => panic!("{e}"),
                    };
                // At this point service units (publications / RPC servers offered by a service
                // bundle) can be already discovered through SD.
                // Call `sdv_main` which contains a business logic. The function is not supposed to
                // return. The execution must be halted only by on_stop request coming from the
                // lifecycle manager.
                debug!("Calling sdv_main...");
                let res = tokio::select! {
                    res = sdv_main(service_bundle) => res,
                    () = cancellation_token.cancelled() => Err(sdv::status::SdvStatus::new(sdv::status::SdvStatusCode::Cancelled)),
                };
                error!("Service bundle loop stopped: {res:?}.");
            });
            // Manually drop the runtime for transparency reason. It will immediately stop all the
            // execution of a business logic and gracefully free all the allocated resources.
            // Discovering of service units offered by this service bundle are no longer possible.
            // NOTE: It will NOT stop any thread created by users themselves. For example by
            // calling `tokio::spawn_blocking` or `std::thread::spawn`. Developers should handle
            // such cases on their own.
            drop(runtime);
        });
    }

    // Called on request to stop a service bundle
    fn on_stop(&mut self) {
        // Trigger cancellation token to exit Tokio runtime execution and drop it
        self.cancellation_token.as_mut().expect("Must have been created on_start").cancel();
        self.cancellation_token = None;
    }
}

// 'sdv_main' is supposed to serve as an entry point for all the business logic of a service.
// The code above might be replace by a single macro which should be used to annotated this
// function.
async fn sdv_main(mut service_bundle: PerfSecond) -> sdv::status::SdvResult<()> {
    let mut subscriber_futures_join_set = tokio::task::JoinSet::new();

    let variants = sdv_mw_rs_com_android_sdv_sample_perf6_perf_second::subscriber::Variant::<
        RepeatedNestedTestMessageMultiPub,
    >::ALL_VARIANTS;

    // Create a vector of futures of `read_test_message` for every variant of a message
    for variant in variants {
        debug!("Waiting for publisher for variant '{variant:?}'...");
        wait_for_publisher_to_be_available(&mut service_bundle, variant).await;
        let sub =
            service_bundle.create_observer(variant, &sdv::mw::SubscribeOptions::default()).await?;
        debug!("Created observer for subscriber for variant '{variant:?}'");
        subscriber_futures_join_set.spawn(read_test_message(sub));
        debug!("Created future for subscriber for variant '{variant:?}'");
    }
    while let Some(e) = subscriber_futures_join_set.join_next().await {
        // One of the futures has completed which indicates an abnormal behavior.
        // Initiating a resubscription could be performed at such a case.
        error!("{e:?}");
    }
    Ok(())
}

// Waits for the `variant` to become available on this or cross-VM.
#[allow(dead_code)]
async fn wait_for_publisher_to_be_available(
    mw_service_bundle: &mut PerfSecond,
    variant: &sdv_mw_rs_com_android_sdv_sample_perf6_perf_second::subscriber::Variant<
        RepeatedNestedTestMessageMultiPub,
    >,
) {
    let mut registration_event_stream = mw_service_bundle
        .create_registration_event_stream(variant, &sdv::mw::SubscribeOptions::default())
        .await
        .expect("unable to generate a registration event");
    debug!("Waiting for publisher {variant:#?}");
    loop {
        debug!("Waiting for publisher loop.");
        match registration_event_stream.next().await {
            Some(sdv::mw::Availability::Available) => break, // Subscription topic registered.
            Some(sdv::mw::Availability::Unavailable) => {
                debug!("Still waiting for publisher...");
            } // Topic unregistered (ignore for now).
            None => {
                debug!("Stream terminated.");
            } // Stream termination (ignore for now).
        }
    }
    debug!("Publisher found");
}

async fn read_test_message(
    mut subscription: std::pin::Pin<
        Box<
            dyn futures::stream::Stream<
                    Item = sdv::status::SdvResult<Vec<RepeatedNestedTestMessageMultiPub>>,
                > + Send,
        >,
    >,
) {
    // Reading incoming messages and logging them
    while let Some(Ok(_message)) = subscription.next().await {
        info!("Received message.");
    }
}
