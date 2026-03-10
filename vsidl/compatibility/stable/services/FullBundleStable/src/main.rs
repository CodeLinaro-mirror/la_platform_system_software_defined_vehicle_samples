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

//! Shared library implementing 'FullBundleStable' service bundle logic.

#![allow(unused_imports)]

use futures::Stream;
use futures_util::stream::StreamExt;
use log::{debug, error, info, warn};
use sdv::mw::RpcClient;
use sdv::mw::SdvComms;
use sdv::mw::{Availability, SubscribeOptions};
use sdv::status::SdvResult;
use std::fmt::Debug;
use std::pin::Pin;
use std::sync::Arc;
use std::time::Duration;
use tokio::time::sleep;
use tokio_util::sync::CancellationToken;

use vsidl_compatibility_test_stable_proto::signals::CabinTemp;
use vsidl_compatibility_test_stable_proto::signals::Status;
use vsidl_compatibility_test_stable_proto::signals::TirePressure;

sdv::lifecycle::register_service_bundle!(FullBundleStableServiceBundle);

struct FullBundleStableServiceBundle {
    cancellation_token: Option<CancellationToken>,
    context: ContextRef,
}

impl ServiceBundle for FullBundleStableServiceBundle {
    fn new(context: ContextRef) -> Self {
        if let Err(err) = sdv::tracing::try_init_tracing() {
            warn!("Failed to init service bundles tracing: {err}");
        }
        Self { cancellation_token: None, context }
    }

    fn on_start(&mut self) {
        debug!("on_start called for service bundle...");
        let context = self.context;
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        let Ok(runtime) =
            tokio::runtime::Builder::new_current_thread().enable_time().enable_io().build()
        else {
            error!("Failed to start the runtime!");
            return;
        };
        debug!("spawning thread for service bundle...");
        let _ = std::thread::spawn(move || {
            runtime.block_on(async move {
                debug!("Creating service bundle...");
                let service_bundle =
                    match sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::FullBundleStable::new(
                        Arc::new(SdvComms{context}),
                        (
                            Arc::new(TireStatusRpcImpl::new()),
                        )
                    ).await {
                        Ok(service) => service,
                        Err(e) => {
                            error!("Failed to create service bundle: {e}");
                            return;
                        }
                    };
                debug!("Calling sdv_main...");
                let res = tokio::select! {
                    res = sdv_main(service_bundle) => res,
                    () = cancellation_token.cancelled() => Err(sdv::status::SdvStatus::new(sdv::status::SdvStatusCode::Cancelled)),
                };
                error!("Service bundle loop stopped: {res:?}.");
            });
            drop(runtime);
        });
    }

    fn on_stop(&mut self) {
        if let Some(token) = self.cancellation_token.as_mut() {
            token.cancel();
        } else {
            warn!("Cancellation token was not created on_start");
        }
        self.cancellation_token = None;
    }
}

async fn wait_for_available(
    mut event_stream: Pin<Box<dyn futures::Stream<Item = Availability> + Send>>,
) {
    loop {
        debug!("Waiting for publisher loop.");
        match event_stream.next().await {
            Some(Availability::Available) => break, // Subscription topic registered.
            Some(Availability::Unavailable) => {
                debug!("Still waiting for publisher...");
            } // Topic unregistered (ignore for now).
            None => {
                debug!("Stream terminated, publisher not found.");
                break;
            } // Stream termination.
        }
    }
    debug!("Publisher found");
}

async fn wait_for_publisher_to_be_available<T>(
    mw_service_bundle: &mut sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::FullBundleStable,
    variant: &sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::subscriber::Channel<T>,
)
where
    T: protobuf::Message
        + Debug
        + sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::subscriber::Metadata
        + sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::UnitType,
{
    debug!("Waiting for publisher {variant:#?}");
    match mw_service_bundle
        .create_registration_event_stream(variant, &SubscribeOptions::default())
        .await
    {
        Ok(stream) => wait_for_available(stream).await,
        Err(e) => error!("unable to generate a registration event for {variant:#?}: {e}"),
    }
}

async fn sdv_main(
    mut service_bundle: sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::FullBundleStable,
) -> sdv::status::SdvResult<()> {
    info!("Starting service bundle 'FullBundleStable'");

    let mut futures_join_set = tokio::task::JoinSet::new();

    if let Some(publisher) = service_bundle.take_publisher(sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::publisher::Channel::<TirePressure>::FRONT_RIGHT) {
        futures_join_set.spawn(handle_tire_pressure_front_right_publisher(publisher));
    } else {
        error!("Failed to take publisher TirePressure#FRONT_RIGHT");
    }

    if let Some(publisher) = service_bundle.take_publisher(sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::publisher::Channel::<TirePressure>::REAR_RIGHT) {
        futures_join_set.spawn(handle_tire_pressure_rear_right_publisher(publisher));
    } else {
        error!("Failed to take publisher TirePressure#REAR_RIGHT");
    }

    if let Some(publisher) = service_bundle.take_publisher(sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::publisher::Channel::<CabinTemp>::UNIQUE) {
        futures_join_set.spawn(handle_cabin_temp_unique_publisher(publisher));
    } else {
        error!("Failed to take publisher CabinTemp#UNIQUE");
    }

    let variant = sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::subscriber::Channel::<TirePressure>::FRONT_LEFT;
    wait_for_publisher_to_be_available(&mut service_bundle, variant).await;
    match service_bundle.create_observer(variant, &sdv::mw::SubscribeOptions::default()).await {
        Ok(observer) => {
            futures_join_set.spawn(handle_tire_pressure_front_left_observer(observer));
        }
        Err(e) => error!("Failed to create observer TirePressure#FRONT_LEFT: {e}"),
    }

    let variant = sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::subscriber::Channel::<TirePressure>::REAR_LEFT;
    wait_for_publisher_to_be_available(&mut service_bundle, variant).await;
    match service_bundle.create_observer(variant, &sdv::mw::SubscribeOptions::default()).await {
        Ok(observer) => {
            futures_join_set.spawn(handle_tire_pressure_rear_left_observer(observer));
        }
        Err(e) => error!("Failed to create observer TirePressure#REAR_LEFT: {e}"),
    }

    if let Some(client) = create_tire_status_rpc_client_with_retry(&mut service_bundle).await {
        futures_join_set.spawn(handle_tire_status_client(client));
    }

    while let Some(e) = futures_join_set.join_next().await {
        error!("Future joined with result: {e:?}");
    }

    Ok(())
}

async fn handle_tire_pressure_front_right_publisher(publisher: sdv::mw::Publisher<TirePressure>) {
    loop {
        sleep(Duration::from_secs(1)).await;
        let message = TirePressure::default();
        info!("Publishing on TirePressure#FRONT_RIGHT");
        if let Err(e) = publisher.publish(&message) {
            error!("Failed to publish on TirePressure#FRONT_RIGHT: {e}");
        }
    }
}
async fn handle_tire_pressure_rear_right_publisher(publisher: sdv::mw::Publisher<TirePressure>) {
    loop {
        sleep(Duration::from_secs(1)).await;
        let message = TirePressure::default();
        info!("Publishing on TirePressure#REAR_RIGHT");
        if let Err(e) = publisher.publish(&message) {
            error!("Failed to publish on TirePressure#REAR_RIGHT: {e}");
        }
    }
}
async fn handle_cabin_temp_unique_publisher(publisher: sdv::mw::Publisher<CabinTemp>) {
    loop {
        sleep(Duration::from_secs(1)).await;
        let message =
            CabinTemp { publishing_bundle: "FullBundleStable".to_string(), ..Default::default() };
        info!("Publishing on CabinTemp#UNIQUE");
        if let Err(e) = publisher.publish(&message) {
            error!("Failed to publish on CabinTemp#UNIQUE: {e}");
        }
    }
}

async fn handle_tire_pressure_front_left_observer(
    mut observer: Pin<Box<dyn Stream<Item = SdvResult<Vec<TirePressure>>> + Send>>,
) {
    while let Some(message) = observer.next().await {
        info!("Received message on TirePressure#FRONT_LEFT: {:?}", message);
    }
}
async fn handle_tire_pressure_rear_left_observer(
    mut observer: Pin<Box<dyn Stream<Item = SdvResult<Vec<TirePressure>>> + Send>>,
) {
    while let Some(message) = observer.next().await {
        info!("Received message on TirePressure#REAR_LEFT: {:?}", message);
    }
}

async fn create_tire_status_rpc_client_with_retry(
    service_bundle: &mut sdv_mw_rs_com_android_sdv_sample_compatibility_stable_full_bundle_stable::FullBundleStable,
) -> Option<com_android_sdv_sample_compatibility_stable_tire_status_rpc::Client> {
    let sleep_duration = Duration::from_secs(1);
    let mut retries = 30;
    loop {
        let client = service_bundle.create_rpc_client::<com_android_sdv_sample_compatibility_stable_tire_status_rpc::Client>(
            sdv::mw::UnitName::builder()
                .package_name("com.android.sdv.sample.compatibility.latest")
                .bundle_name("FullBundle")
                .service_unit_name("tire-status-front-left")
                .instance_name("instance")
                .build()
                .unwrap(),
            sdv::mw::ClientOptions::default(),
        ).await;
        if let Ok(client) = client {
            return Some(client);
        }
        retries -= 1;
        if retries < 0 {
            error!("Failed to create client after retries");
            return None;
        }
        sleep(sleep_duration).await;
    }
}

async fn handle_tire_status_client(
    client: com_android_sdv_sample_compatibility_stable_tire_status_rpc::Client,
) {
    loop {
        // TODO: Modify the frequency of sending requests here.
        sleep(Duration::from_secs(1)).await;
        // TODO: Modify the request content here.
        let request = Status::default();
        info!("Sending request on FullBundleStable/TireStatus");
        match client.SetStatus(&request).await {
            Ok(response) => {
                // TODO: Implement your logic to handle the response here.
                info!("Received response on FullBundleStable/TireStatus: {:?}", response);
            }
            Err(e) => {
                error!("Failed to send request on FullBundleStable/TireStatus: {e}");
            }
        }
    }
}

struct TireStatusRpcImpl {}

impl TireStatusRpcImpl {
    fn new() -> Self {
        Self {}
    }
}

#[async_trait::async_trait]
impl com_android_sdv_sample_compatibility_stable_tire_status_rpc::Interface for TireStatusRpcImpl {
    async fn SetStatus(
        &self,
        _caller_id: sdv::comms::id::ServiceFqin,
        request: &Status,
    ) -> sdv::status::SdvResult<Status> {
        info!("Received request on FullBundleStable/TireStatus: {:?}", request);
        // TODO: Implement your RPC logic here.
        let response = Status::default();
        Ok(response)
    }
}
