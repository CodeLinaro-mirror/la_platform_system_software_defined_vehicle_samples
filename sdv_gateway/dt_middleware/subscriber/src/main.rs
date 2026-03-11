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
use log::{debug, info, warn};
use sdv::comms::{id::ServiceFqin, ContextRef};
use sdv::log::init_logger;
use sdv::mw::clientlib::SubscriberDescriptorFull;
use sdv::mw::{clientlib, Availability};
use sdv::mw::{SdvComms, SubscribeOptions};
use sdv_gateway_dt_samples_proto::{mirror::MirrorPositionAdjust, tire::TirePressure};
use std::str::FromStr;
use std::sync::Arc;

const LOG_TAG: &str = "dt_mw_subscriber";
const FQIN_STR: &str = "vm-cdc:com.android.sdv.samples.gateway.DtSubscriber/default";

async fn wait_for_publisher_to_be_available<Proto: protobuf::MessageFull>(
    comms: Arc<SdvComms>,
    descriptor: &SubscriberDescriptorFull<Proto>,
) {
    debug!("Waiting for publisher {descriptor:#?}");
    let mut event_stream = clientlib::create_registration_event_stream(comms.as_ref(), descriptor)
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

async fn wait_and_subscribe<Proto: protobuf::MessageFull>(
    comms: Arc<SdvComms>,
    topic_name: &'static str,
) {
    let descriptor = SubscriberDescriptorFull::<Proto>::new(topic_name);
    loop {
        wait_for_publisher_to_be_available(comms.clone(), &descriptor).await;
        info!("Publisher for topic {:?} created!", topic_name);

        let mut observer = {
            clientlib::create_observer(comms.as_ref(), &descriptor, &SubscribeOptions::default())
                .await
                .unwrap()
        };

        while let Some(Ok(message)) = observer.next().await {
            info!("Subscribed message from {:?} received: {:?}", topic_name, message);
        }
        info!("Observer to {:?} aborted!", topic_name);
    }
}

#[tokio::main]
async fn main() {
    init_logger(LOG_TAG).unwrap();

    binder::ProcessState::start_thread_pool();

    let fqin = ServiceFqin::from_str(FQIN_STR).unwrap();
    let context = ContextRef::create(fqin);
    let comms = Arc::new(SdvComms { context });

    let mut futures_join_set = tokio::task::JoinSet::new();

    let mirror_topic = "mirror-position-adjust-instances-car-monitor-app";
    futures_join_set.spawn(wait_and_subscribe::<MirrorPositionAdjust>(comms.clone(), mirror_topic));

    let tire_topic = "tire-pressure-instances-car-monitor-app";
    futures_join_set.spawn(wait_and_subscribe::<TirePressure>(comms.clone(), tire_topic));

    while let Some(result) = futures_join_set.join_next().await {
        warn!("{result:?}");
    }
}
