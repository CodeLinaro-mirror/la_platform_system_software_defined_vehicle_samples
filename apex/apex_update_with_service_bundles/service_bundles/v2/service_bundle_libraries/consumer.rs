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

//! Shared library implementing 'Consumer' service bundle logic.

use apex_sample_tire_proto_v2::dt::TirePressure;
use apex_sample_tire_proto_v2::rpc::{GetTireStatusRequest, TireLocation};
use com_android_sdv_sample_apex_provider_tire_status_rpc::Client as TireStatusRpcClient;
use futures::StreamExt;
use log::{debug, error};
use sdv::mw::{ClientOptions, UnitName};
use sdv_mw_rs_com_android_sdv_sample_apex_consumer_consumer::Consumer;
use sdv_mw_rs_comms::RpcClient;
use sdv_mw_rs_sdv_comms::SdvComms;
use std::sync::Arc;
use std::time::Duration;
use tokio_util::sync::CancellationToken;

sdv_lifecycle_client::register_service_bundle!(ConsumerServiceBundle);

struct ConsumerServiceBundle {
    // Used to shutdown a runtime after on_stop request
    cancellation_token: Option<CancellationToken>,
    // Entry point for comm stack APIs
    context: sdv_comms::ContextRef,
}

impl ServiceBundle for ConsumerServiceBundle {
    // Called once with the process creation
    fn new(context: sdv_comms::ContextRef) -> ConsumerServiceBundle {
        ConsumerServiceBundle { cancellation_token: None, context }
    }

    // Called on request to start a service bundle
    fn on_start(&mut self) {
        let context = self.context;
        debug!("Starting {}.", context.get_self_fqin());
        // Create a cancellation token and pass it down the thread to a runtime
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        let Ok(runtime) =
            tokio::runtime::Builder::new_current_thread().enable_time().enable_io().build()
        else {
            panic!("Failed to start the runtime!");
        };
        // Since we must not block the current thread - we spawn our own and detach it
        let _ = std::thread::spawn(move || {
            // Due to async nature of MW/Comms APIs we have to execute a service bundle inside
            // a runtime (Tokio)
            runtime.block_on(async move {
                // Create a middleware generated service bundle object
                let service_bundle =
                    match Consumer::new(Arc::new(SdvComms{context})).await {
                        Ok(service) => service,
                        Err(e) => panic!("{e}"),
                    };
                // At this point service units (publications / RPC servers offered by a service
                // bundle) can be already discovered through SD.
                // Call `sdv_main` which contains a business logic. The function is not supposed to
                // return. The execution must be halted only by on_stop request coming from the
                // lifecycle manager.
                let res = tokio::select! {
                    res = sdv_main(service_bundle) => res,
                    () = cancellation_token.cancelled() => Err(sdv_status_rs::SdvStatus::new(sdv_status_rs::SdvStatusCode::Cancelled)),
                };
                debug!("Service bundle loop stopped: {res:?}.");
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

// Waits for the RPC client to become available on this or cross-VM.
async fn wait_for_rpc_to_be_available(
    service_bundle: &mut Consumer,
) -> sdv_status_rs::SdvResult<TireStatusRpcClient> {
    let sleep_duration = Duration::from_secs(1);
    let mut retries = 30;
    debug!("Waiting for RPC server to become available.");
    loop {
        let result = service_bundle
            .create_rpc_client::<TireStatusRpcClient>(
                UnitName::builder()
                    .package_name("com.android.sdv.sample.apex.provider")
                    .bundle_name("Provider")
                    .service_unit_name(TireStatusRpcClient::DEFAULT_UNIT_NAME)
                    .build()
                    .unwrap(),
                ClientOptions::default(),
            )
            .await;
        if result.is_ok() {
            return result;
        }
        retries -= 1;
        if retries < 0 {
            return result;
        }
        // Retry after sleep
        tokio::time::sleep(sleep_duration).await;
    }
}

// Waits for the `variant` to become available on this or cross-VM.
async fn wait_for_publisher_to_be_available(
    service_bundle: &mut Consumer,
    variant: &sdv_mw_rs_com_android_sdv_sample_apex_consumer_consumer::subscriber::Variant<
        TirePressure,
    >,
) {
    let mut registration_event_stream = service_bundle
        .create_registration_event_stream(variant, &sdv_mw_rs_comms::SubscribeOptions::default())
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

// 'sdv_main' is supposed to serve as an entry point for all the business logic of a service.
// The code above might be replace by a single macro which should be used to annotated this
// function.
async fn sdv_main(mut service_bundle: Consumer) -> sdv_status_rs::SdvResult<()> {
    let variants = sdv_mw_rs_com_android_sdv_sample_apex_consumer_consumer::subscriber::Variant::<
        TirePressure,
    >::ALL_VARIANTS;
    // Calls RPC
    let client = wait_for_rpc_to_be_available(&mut service_bundle).await?;

    let request = GetTireStatusRequest {
        tire: TireLocation::FRONT_LEFT.into(),
        new_req_field: 1,
        ..Default::default()
    };
    match client.GetTirePressure(&request).await {
        Ok(response) => debug!(
            "Consumer consuming tire pressure data: {:#?} and new response field data: {:#?}",
            response.pressure, response.new_res_field
        ),
        Err(e) => error!("GetTirePressure failed: {e}"),
    };

    // Subscribes topic
    let mut subscription_futures = tokio::task::JoinSet::new();

    // Create a vector of futures of `monitor_pressure` for every variant of a message
    for variant in variants {
        wait_for_publisher_to_be_available(&mut service_bundle, variant).await;
        let sub = service_bundle
            .create_observer(variant, &sdv_mw_rs_comms::SubscribeOptions::default())
            .await?;
        subscription_futures.spawn(monitor_pressure(sub));
    }
    while let Some(e) = subscription_futures.join_next().await {
        // One of the futures has completed which indicates an abnormal behavior.
        // Initiating a resubscription could be performed at such a case.
        debug!("{e:?}");
    }
    Ok(())
}

async fn monitor_pressure(
    mut subscription: std::pin::Pin<
        Box<dyn futures::stream::Stream<Item = sdv_status_rs::SdvResult<Vec<TirePressure>>> + Send>,
    >,
) {
    // Reading incoming messages and logging them
    while let Some(Ok(message)) = subscription.next().await {
        debug!("Consumer reading subscribed data: {message:?}");
    }
}
