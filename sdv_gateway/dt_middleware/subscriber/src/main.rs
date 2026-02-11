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

//! Data tunnel subscriber using middleware.

use futures::StreamExt;
use log::{info, warn};
use sdv::comms::{id::ServiceFqin, ContextRef};
use sdv::log::init_logger;
use sdv::mw::{SdvComms, SubscribeOptions};
use sdv_gateway_dt_samples_proto::{mirror::MirrorPositionAdjust, tire::TirePressure};
use sdv_mw_rs_com_android_sdv_samples_gateway_dt_subscriber::subscriber::Variant as DtSubscriberVariant;
use sdv_mw_rs_com_android_sdv_samples_gateway_dt_subscriber::{subscriber, DtSubscriber, UnitType};
use std::fmt::Debug;
use std::str::FromStr;
use std::sync::Arc;
use tokio::sync::Mutex;

const LOG_TAG: &str = "dt_mw_subscriber";
const FQIN_STR: &str = "vm-cdc:com.android.sdv.samples.gateway.DtSubscriber/default";

#[allow(dead_code)]
async fn wait_for_publisher_to_be_available<
    M: ::protobuf::Message + subscriber::Metadata + UnitType + Debug + 'static,
>(
    service_bundle: Arc<Mutex<DtSubscriber>>,
    variant: &DtSubscriberVariant<M>,
) {
    let mut event_stream = {
        service_bundle
            .lock()
            .await
            .create_registration_event_stream(variant, &SubscribeOptions::default())
            .await
            .unwrap()
    };

    info!("Waiting for publisher {variant:?}");
    loop {
        match event_stream.next().await {
            Some(sdv::mw::Availability::Available) => {
                info!("Publisher {variant:?} found");
                break;
            }
            Some(sdv::mw::Availability::Unavailable) => {
                info!("Publisher {variant:?} is no longer available");
            }
            None => {
                info!("Unexpected event received");
            }
        }
    }
}

async fn wait_and_subscribe<
    M: ::protobuf::Message + subscriber::Metadata + UnitType + Debug + 'static,
>(
    service_bundle: Arc<Mutex<DtSubscriber>>,
    variant: &DtSubscriberVariant<M>,
) {
    loop {
        wait_for_publisher_to_be_available(service_bundle.clone(), variant).await;
        let mut sub = {
            service_bundle
                .lock()
                .await
                .create_observer(variant, &SubscribeOptions::default())
                .await
                .unwrap()
        };

        info!("Publisher for {variant:?} created!");
        while let Some(Ok(messages)) = sub.next().await {
            info!("Subscribed message from {variant:?} received: {:?}", messages.as_slice());
        }
        info!("Subscription to {variant:?} aborted!");
    }
}

#[tokio::main]
async fn main() {
    init_logger(LOG_TAG).unwrap();

    binder::ProcessState::start_thread_pool();

    let fqin = ServiceFqin::from_str(FQIN_STR).unwrap();
    let context = ContextRef::create(fqin);
    let comms = Arc::new(SdvComms { context });

    let dt_subscriber = Arc::new(Mutex::new(DtSubscriber::new(comms.clone()).await.unwrap()));

    let mut futures_join_set = tokio::task::JoinSet::new();

    for variant in DtSubscriberVariant::<TirePressure>::ALL_VARIANTS {
        futures_join_set.spawn(wait_and_subscribe(dt_subscriber.clone(), variant));
    }

    for variant in DtSubscriberVariant::<MirrorPositionAdjust>::ALL_VARIANTS {
        futures_join_set.spawn(wait_and_subscribe(dt_subscriber.clone(), variant));
    }

    while let Some(result) = futures_join_set.join_next().await {
        warn!("{result:?}");
    }
}
