// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//!  SOME/IP sample subscriber and client for CUJ_CORE-23.

use com_android_sdv_someip_cuj23_some_ip_interface_rpc::Client;
use sdv_mw_rs_com_android_sdv_sample_someip_service_bundle_cuj23_bar::{
    subscriber, ServiceBundleCuj23Bar,
};
use std::sync::Arc;

use sdv::mw::ClientOptions;
use sdv::mw::RpcClient;
use sdv::mw::SdvComms;
use sdv::mw::SubscribeOptions;
use sdv::mw::UnitName;

use futures::StreamExt;

use someip_messages_catalog::cuj23_someip_message::{Cuj23SomeIpPayload, DoubleNumRequest};
use tokio::time::Duration;

const REQUEST_INTERVAL_MILLIS: u64 = 1000;

struct SampleServiceBundle {
    context: ContextRef,
}

sdv::lifecycle::register_service_bundle!(SampleServiceBundle);

impl ServiceBundle for SampleServiceBundle {
    fn new(context: ContextRef) -> Self {
        log::debug!("Creating {}.", context.get_self_fqin());
        Self { context }
    }

    fn on_start(&mut self) {
        log::debug!("Starting {}.", self.context.get_self_fqin());

        let Ok(runtime) =
            tokio::runtime::Builder::new_current_thread().enable_time().enable_io().build()
        else {
            panic!("Failed to start the tokio runtime!");
        };
        let context = self.context;
        let _ = std::thread::spawn(move || {
            runtime.block_on(async move {
                let sdv_comms = SdvComms { context };
                let cuj23_bar_bundle = ServiceBundleCuj23Bar::new(Arc::new(sdv_comms))
                    .await
                    .expect("Service bundle CUJ23 Bar service should start");

                bundle_main(cuj23_bar_bundle).await;
                log::debug!("Stopped execution of bundle {}.", context.get_self_fqin());
            });
            drop(runtime);
        });
    }

    fn on_stop(&mut self) {
        log::debug!("Stopping {}.", self.context.get_self_fqin());
    }
}

/// Main entry point for service bundle
async fn bundle_main(mut cuj23_bar_bundle: ServiceBundleCuj23Bar) {
    let mut registration_event_stream = cuj23_bar_bundle
        .create_registration_event_stream(
            subscriber::Variant::<Cuj23SomeIpPayload>::UNIQUE,
            &SubscribeOptions::default(),
        )
        .await
        .expect("Unable to create a registration event stream");

    log::debug!("Waiting for CUJ23 Bar SOME/IP publisher");
    loop {
        if let Some(sdv::mw::Availability::Available) = registration_event_stream.next().await {
            break;
        } else {
            log::debug!("Received a change in publication availablility, not started yet");
        }
    }
    log::debug!("CUJ23 Bar SOME/IP payload publisher is registered!");

    let payload_observer = cuj23_bar_bundle
        .create_observer(
            subscriber::Variant::<Cuj23SomeIpPayload>::UNIQUE,
            &sdv::mw::SubscribeOptions::default(),
        )
        .await
        .expect("Unable to create observer");

    tokio::spawn(async move { monitor_publication(payload_observer).await });

    let client: Client = cuj23_bar_bundle
        .create_rpc_client(
            UnitName::builder()
                .package_name("com.android.sdv.someip")
                .bundle_name("SomeIpBroker")
                .service_unit_name(Client::DEFAULT_UNIT_NAME)
                .build()
                .unwrap(),
            ClientOptions::builder().timeout_in_sec(3).build().expect("invalid ClientOptions"),
        )
        .await
        .expect("Client should be created");

    let mut request = 0;

    loop {
        tokio::time::sleep(Duration::from_millis(REQUEST_INTERVAL_MILLIS)).await;
        let rpc_request = DoubleNumRequest { request, ..Default::default() };
        log::info!("Sending request to double value {request}");
        match client.DoubleNum(&rpc_request).await {
            Ok(response) => {
                log::info!("Received response {}", response.response);
                request += 1;
            }
            Err(e) => {
                log::error!("Received error on RPC Request! - {e:?}");
            }
        }
    }
}

async fn monitor_publication(
    mut payload_observer: std::pin::Pin<
        Box<
            dyn futures::stream::Stream<Item = sdv::status::SdvResult<Vec<Cuj23SomeIpPayload>>>
                + Send,
        >,
    >,
) {
    let mut messages_received: usize = 0;
    let mut errors_detected: usize = 0;
    loop {
        match payload_observer.next().await {
            Some(Ok(messages)) => {
                messages_received = messages_received.saturating_add(messages.len());
                log::debug!("So far received {messages_received} messages successfully!");
                for message in messages {
                    log::debug!("Message has value {}", message.value);
                }
            }
            Some(Err(e)) => {
                errors_detected = errors_detected.saturating_add(1);
                log::error!("Received error! - {e:?}");
                log::error!("So far received {errors_detected} errors!");
            }
            _ => {
                log::error!("Got none on Cuj23SomeIpPayload observer");
            }
        }
    }
}
