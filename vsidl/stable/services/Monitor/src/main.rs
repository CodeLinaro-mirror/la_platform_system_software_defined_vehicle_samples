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

//! Shared library implementing 'Monitor' service bundle logic.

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

use protobuf::well_known_types::empty::Empty;
use stable_sample_tire_proto::tire::TireInfoResponse;
use stable_sample_tire_proto::tire::TirePressure;
use stable_sample_tire_range_proto::tire_range::TirePressureRange;

sdv::lifecycle::register_service_bundle!(MonitorServiceBundle);

struct MonitorServiceBundle {
    cancellation_token: Option<CancellationToken>,
    context: ContextRef,
}

impl ServiceBundle for MonitorServiceBundle {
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
            panic!("Failed to start the runtime!");
        };
        debug!("spawning thread for service bundle...");
        let _ = std::thread::spawn(move || {
            runtime.block_on(async move {
                let comms = Arc::new(SdvComms{context});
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
        self.cancellation_token.as_mut().expect("Must have been created on_start").cancel();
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
    let mut event_stream = clientlib::create_registration_event_stream(comms, channel)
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
                break;
            } // Stream termination.
        }
    }
    debug!("Publisher found");
}

async fn sdv_main(comms: Arc<dyn Communicate>) -> sdv::status::SdvResult<()> {
    info!("Starting service bundle 'Monitor'");

    debug!("Creating service bundle...");
    let mut _service_bundle =
        match sdv_mw_rs_com_android_sdv_sample_vsidl_monitor::Monitor::builder()
            .set_comms(comms.clone())
            .build()
            .await
        {
            Ok(service) => service,
            Err(e) => panic!("{e}"),
        };

    let mut futures_join_set = tokio::task::JoinSet::new();

    let publisher =
        _service_bundle
            .take_publisher(
                sdv_mw_rs_com_android_sdv_sample_vsidl_monitor::publisher::Channel::<
                    TirePressureRange,
                >::RANGE,
            )
            .expect("Failed to take publisher TirePressureRange#range");
    futures_join_set.spawn(handle_tire_pressure_range_range_publisher(publisher));

    let variant = sdv_mw_rs_com_android_sdv_sample_vsidl_monitor::subscriber::Channel::<TirePressure>::PRESSURE;
    wait_for_publisher_to_be_available(comms.as_ref(), variant).await;
    let observer = sdv::mw::clientlib::create_observer(
        comms.as_ref(),
        variant,
        &sdv::mw::SubscribeOptions::default(),
    )
    .await
    .expect("Failed to create observer TirePressure#PRESSURE");
    futures_join_set.spawn(handle_tire_pressure_pressure_observer(observer));

    let client = create_tire_service_rpc_client_with_retry(comms.as_ref()).await;
    futures_join_set.spawn(handle_tire_service_client(client));

    while let Some(e) = futures_join_set.join_next().await {
        error!("Future joined with result: {e:?}");
    }

    Ok(())
}

async fn handle_tire_pressure_range_range_publisher(
    publisher: sdv::mw::Publisher<TirePressureRange>,
) {
    loop {
        // TODO: Modify the frequency of publishing messages here.
        sleep(Duration::from_secs(1)).await;
        // TODO: Modify the message content here.
        let message = TirePressureRange::default();
        info!("Publishing on TirePressureRange#RANGE");
        publisher.publish(&message).unwrap();
    }
}

async fn handle_tire_pressure_pressure_observer(
    mut observer: Pin<Box<dyn Stream<Item = SdvResult<Vec<TirePressure>>> + Send>>,
) {
    while let Some(message) = observer.next().await {
        // TODO: Implement your logic to handle received messages here.
        info!("Received message on TirePressure#PRESSURE: {:?}", message);
    }
}

async fn create_tire_service_rpc_client_with_retry(
    comms: &dyn sdv::mw::Communicate,
) -> com_android_sdv_sample_vsidl_tire_service_rpc::Client {
    let sleep_duration = Duration::from_secs(1);
    let mut retries = 30;
    loop {
        let client = sdv::mw::clientlib::create_rpc_client::<
            com_android_sdv_sample_vsidl_tire_service_rpc::Client,
        >(
            comms,
            sdv::mw::UnitName::builder()
                .package_name("com.android.sdv.sample.vsidl")
                .bundle_name("Manager")
                .service_unit_name(
                    com_android_sdv_sample_vsidl_tire_service_rpc::Client::DEFAULT_UNIT_NAME,
                )
                .instance_name("instance")
                .build()
                .unwrap(),
            sdv::mw::ClientOptions::default(),
        )
        .await;
        if let Ok(client) = client {
            return client;
        }
        retries -= 1;
        if retries < 0 {
            panic!("Failed to create client");
        }
        sleep(sleep_duration).await;
    }
}

async fn handle_tire_service_client(client: com_android_sdv_sample_vsidl_tire_service_rpc::Client) {
    loop {
        // TODO: Modify the frequency of sending requests here.
        sleep(Duration::from_secs(1)).await;
        // TODO: Modify the request content here.
        let request = Empty::default();
        info!("Sending request on Monitor/TireService");
        let response = client.GetTireInfo(&request).await.unwrap();
        // TODO: Implement your logic to handle the response here.
        info!("Received response on Monitor/TireService: {:?}", response);
    }
}
