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

//! Shared library implementing 'FullBundle' service bundle logic.

#![allow(unused_imports)]

use futures::Stream;
use futures_util::stream::StreamExt;
use log::{debug, error, info, warn};
use sdv::mw::RpcClient;
use sdv::mw::SdvComms;
use sdv::mw::{clientlib, Availability, Communicate, SubscribeOptions};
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

sdv::lifecycle::register_service_bundle!(FullBundleServiceBundle);

struct FullBundleServiceBundle {
    cancellation_token: Option<CancellationToken>,
    context: ContextRef,
}

impl ServiceBundle for FullBundleServiceBundle {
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
                let comms = Arc::new(SdvComms { context });
                debug!("Calling sdv_main...");
                let res = tokio::select! {
                    res = sdv_main(comms) => res,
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
    let mut event_stream = match clientlib::create_registration_event_stream(comms, channel).await {
        Ok(stream) => stream,
        Err(e) => {
            error!("unable to generate a registration event for {channel:#?}: {e}");
            return;
        }
    };

    loop {
        debug!("Waiting for publisher loop.");
        match event_stream.next().await {
            Some(Availability::Available) => break, // Subscription topic registered.
            Some(Availability::Unavailable) => {
                debug!("Still waiting for publisher...");
            } // Topic unregistered (ignore for now).
            None => {
                debug!("Stream terminated.");
                break;
            } // Stream termination.
        }
    }
    debug!("Publisher found");
}

async fn sdv_main(comms: Arc<dyn Communicate>) -> sdv::status::SdvResult<()> {
    info!("Starting service bundle 'FullBundle'");

    debug!("Creating service bundle...");
    let mut _service_bundle =
        sdv_mw_rs_com_android_sdv_sample_compatibility_latest_full_bundle::FullBundle::builder()
            .set_comms(comms.clone())
            .set_server_com_android_sdv_sample_compatibility_stable_tire_status(Arc::new(
                TireStatusRpcImpl::new(),
            ))
            .build()
            .await
            .map_err(|e| {
                error!("Failed to build service bundle: {e}");
                e
            })?;

    let mut futures_join_set = tokio::task::JoinSet::new();

    if let Ok(publisher) = clientlib::create_publisher(
        comms.as_ref(),
        sdv_mw_rs_com_android_sdv_sample_compatibility_latest_full_bundle::publisher::Channel::<
            TirePressure,
        >::FRONT_LEFT,
    )
    .await
    {
        futures_join_set.spawn(handle_tire_pressure_front_left_publisher(publisher));
    } else {
        error!("Failed to create publisher TirePressure#front-left");
    }

    if let Ok(publisher) = clientlib::create_publisher(
        comms.as_ref(),
        sdv_mw_rs_com_android_sdv_sample_compatibility_latest_full_bundle::publisher::Channel::<
            TirePressure,
        >::REAR_LEFT,
    )
    .await
    {
        futures_join_set.spawn(handle_tire_pressure_rear_left_publisher(publisher));
    } else {
        error!("Failed to create publisher TirePressure#rear-left");
    }

    let variant =
        sdv_mw_rs_com_android_sdv_sample_compatibility_latest_full_bundle::subscriber::Channel::<
            TirePressure,
        >::COM_ANDROID_SDV_SAMPLE_COMPATIBILITY_STABLE_TIRE_PRESSURE_FRONT_RIGHT;
    wait_for_publisher_to_be_available(comms.as_ref(), variant).await;
    if let Ok(observer) =
        clientlib::create_observer(comms.as_ref(), variant, &sdv::mw::SubscribeOptions::default())
            .await
    {
        futures_join_set.spawn(handle_tire_pressure_com_android_sdv_sample_compatibility_stable_tire_pressure_front_right_observer(observer));
    } else {
        error!("Failed to create observer TirePressure#COM_ANDROID_SDV_SAMPLE_COMPATIBILITY_STABLE_TIRE_PRESSURE_FRONT_RIGHT");
    }

    let variant =
        sdv_mw_rs_com_android_sdv_sample_compatibility_latest_full_bundle::subscriber::Channel::<
            TirePressure,
        >::REAR_RIGHT;
    wait_for_publisher_to_be_available(comms.as_ref(), variant).await;
    if let Ok(observer) =
        clientlib::create_observer(comms.as_ref(), variant, &sdv::mw::SubscribeOptions::default())
            .await
    {
        futures_join_set.spawn(handle_tire_pressure_rear_right_observer(observer));
    } else {
        error!("Failed to create observer TirePressure#REAR_RIGHT");
    }

    let variant =
        sdv_mw_rs_com_android_sdv_sample_compatibility_latest_full_bundle::subscriber::Channel::<
            CabinTemp,
        >::COM_ANDROID_SDV_SAMPLE_COMPATIBILITY_STABLE_CABIN_TEMP_UNIQUE;
    wait_for_publisher_to_be_available(comms.as_ref(), variant).await;
    if let Ok(observer) =
        clientlib::create_observer(comms.as_ref(), variant, &sdv::mw::SubscribeOptions::default())
            .await
    {
        futures_join_set.spawn(
            handle_cabin_temp_com_android_sdv_sample_compatibility_stable_cabin_temp_unique_observer(
                observer,
            ),
        );
    } else {
        error!("Failed to create observer CabinTemp#COM_ANDROID_SDV_SAMPLE_COMPATIBILITY_STABLE_CABIN_TEMP_UNIQUE");
    }

    if let Some(client) = create_tire_status_rpc_client_with_retry(comms.as_ref()).await {
        futures_join_set.spawn(handle_tire_status_client(client));
    }

    while let Some(e) = futures_join_set.join_next().await {
        error!("Future joined with result: {e:?}");
    }

    Ok(())
}

async fn handle_tire_pressure_front_left_publisher(publisher: sdv::mw::Publisher<TirePressure>) {
    loop {
        // TODO: Modify the frequency of publishing messages here.
        sleep(Duration::from_secs(1)).await;
        // TODO: Modify the message content here.
        let message = TirePressure::default();
        info!("Publishing on TirePressure#FRONT_LEFT");
        if let Err(e) = publisher.publish(&message) {
            error!("Failed to publish on TirePressure#FRONT_LEFT: {e}");
        }
    }
}
async fn handle_tire_pressure_rear_left_publisher(publisher: sdv::mw::Publisher<TirePressure>) {
    loop {
        // TODO: Modify the frequency of publishing messages here.
        sleep(Duration::from_secs(1)).await;
        // TODO: Modify the message content here.
        let message = TirePressure::default();
        info!("Publishing on TirePressure#REAR_LEFT");
        if let Err(e) = publisher.publish(&message) {
            error!("Failed to publish on TirePressure#REAR_LEFT: {e}");
        }
    }
}

async fn handle_tire_pressure_com_android_sdv_sample_compatibility_stable_tire_pressure_front_right_observer(
    mut observer: Pin<Box<dyn Stream<Item = SdvResult<Vec<TirePressure>>> + Send>>,
) {
    while let Some(message) = observer.next().await {
        // TODO: Implement your logic to handle received messages here.
        info!("Received message on TirePressure#COM_ANDROID_SDV_SAMPLE_COMPATIBILITY_STABLE_TIRE_PRESSURE_FRONT_RIGHT: {:?}", message);
    }
}
async fn handle_tire_pressure_rear_right_observer(
    mut observer: Pin<Box<dyn Stream<Item = SdvResult<Vec<TirePressure>>> + Send>>,
) {
    while let Some(message) = observer.next().await {
        // TODO: Implement your logic to handle received messages here.
        info!("Received message on TirePressure#REAR_RIGHT: {:?}", message);
    }
}
async fn handle_cabin_temp_com_android_sdv_sample_compatibility_stable_cabin_temp_unique_observer(
    mut observer: Pin<Box<dyn Stream<Item = SdvResult<Vec<CabinTemp>>> + Send>>,
) {
    while let Some(message) = observer.next().await {
        // TODO: Implement your logic to handle received messages here.
        info!("Received message on CabinTemp#COM_ANDROID_SDV_SAMPLE_COMPATIBILITY_STABLE_CABIN_TEMP_UNIQUE: {:?}", message);
    }
}

async fn create_tire_status_rpc_client_with_retry(
    comms: &dyn sdv::mw::Communicate,
) -> Option<com_android_sdv_sample_compatibility_stable_tire_status_rpc::Client> {
    use sdv_mw_rs_com_android_sdv_sample_compatibility_latest_full_bundle::client;

    info!("Waiting for TireStatus to be available...");
    let mut event_stream = match clientlib::create_server_registration_event_stream(
        comms,
        client::Descriptor::<com_android_sdv_sample_compatibility_stable_tire_status_rpc::Client>::TIRE_STATUS_FRONT_RIGHT,
    )
    .await {
        Ok(stream) => stream,
        Err(e) => {
            error!("Failed to create registration event stream: {e}");
            return None;
        }
    };

    while let Some(event) = event_stream.next().await {
        if event == Availability::Available {
            info!("TireStatus is available.");
            break;
        }
    }

    info!("Creating client for TireStatus");
    match clientlib::create_rpc_client(
        comms,
        client::Descriptor::<com_android_sdv_sample_compatibility_stable_tire_status_rpc::Client>::TIRE_STATUS_FRONT_RIGHT,
        sdv::mw::ClientOptions::default(),
    )
    .await {
        Ok(client) => Some(client),
        Err(e) => {
            error!("Failed to create client: {e}");
            None
        }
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
        info!("Sending request on FullBundle/TireStatus");
        match client.SetStatus(&request).await {
            Ok(response) => {
                // TODO: Implement your logic to handle the response here.
                info!("Received response on FullBundle/TireStatus: {:?}", response);
            }
            Err(e) => {
                error!("Failed to send request on FullBundle/TireStatus: {e}");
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
        info!("Received request on FullBundle/TireStatus: {:?}", request);
        // TODO: Implement your RPC logic here.
        let response = Status::default();
        Ok(response)
    }
}
