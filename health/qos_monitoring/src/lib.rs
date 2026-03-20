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
//! Qos monitoring sample
use health_api::health_topic::ServiceHeartbeat;
use health_api::qos_heartbeat::QosHeartbeat;
use log::info;
use protobuf::MessageField;
use sdv_lifecycle_client::register_service_bundle;
use sdv_mw_clientlib::create_publisher;
use sdv_mw_rs_com_android_sdv_sample_oem_health_qos_monitored_topic_subscriber_bundle::PublisherDescriptors;
use sdv_mw_rs_comms::Publisher;
use sdv_mw_rs_sdv_comms::SdvComms;
use sdv_status_rs::SdvResult;
use sdv_status_rs::SdvStatus;
use sdv_status_rs::SdvStatusCode;
use std::mem;
use std::time::Duration;
use std::time::SystemTime;

use tokio::runtime::Builder;
use tokio::runtime::Runtime;

register_service_bundle!(TopicSubscribingBundle);
struct TopicSubscribingBundle {
    context: ContextRef,
    runtime: Option<Runtime>,
}

impl ServiceBundle for TopicSubscribingBundle {
    fn new(context: ContextRef) -> Self {
        Self { context, runtime: None }
    }

    fn on_start(&mut self) {
        let fqin = self.context.get_self_fqin();
        info!("Hello World from {}. ", fqin);

        let runtime = Builder::new_multi_thread()
            .worker_threads(4)
            .thread_name("tokio-pool")
            .enable_all()
            .build()
            .unwrap();

        runtime.spawn(main(self.context));

        self.runtime = Some(runtime);
    }

    fn on_stop(&mut self) {
        info!("Stopping {}.", self.context.get_self_fqin());
        mem::take(&mut self.runtime).unwrap().shutdown_background();
    }
}

async fn main(context: ContextRef) -> SdvResult<()> {
    let (pub_ch1, pub_ch2) = get_mw_publishers(context).await?;
    let task1 = tokio::spawn(publish_frequency_violation_qos_hb(pub_ch1));
    let task2 = tokio::spawn(publish_latency_violation_qos_hb(pub_ch2));
    let task2 = tokio::spawn(publish_aliveness_hb(pub_ch2));

    task1
        .await
        .map_err(|_| SdvStatus::with_message(SdvStatusCode::Internal, "Tokio join error task1"))
        .flatten()?;
    task2
        .await
        .map_err(|_| SdvStatus::with_message(SdvStatusCode::Internal, "Tokio join error task1"))
        .flatten()?;

    Ok(())
}

async fn get_mw_publishers(
    context: ContextRef,
) -> SdvResult<(Publisher<QosHeartbeat>, Publisher<QosHeartbeat>)> {
    let mw_comms = SdvComms { context };

    let pub1 =
        create_publisher(&mw_comms, PublisherDescriptors::<QosHeartbeat>::QOS_HB_TOPIC_1).await?;
    let pub2 =
        create_publisher(&mw_comms, PublisherDescriptors::<QosHeartbeat>::QOS_HB_TOPIC_2).await?;

    let pub3 = create_publisher::<Channel<ServiceHeartbeat>>(
        &mw_comms,
        Channel::<QosHeartbeat>::ARBITRARY_TOPIC,
    )
    .await?;

    Ok((pub1, pub2, pub3))
}

/// For the purpose of this sample, we are sending QOS HBs that indicate
/// QOS violations. These consts lead to a QOS violation. See the
/// health configuration of this bundle, for the thresholds that are violated.
const PERIOD_BIGGER_THAN_ALLOWED_TOPIC1: Duration = Duration::from_millis(200);
// Arbitrary, as channel not latency monitored:
const ARBITRARY_LATENCY_TOPIC1: Duration = Duration::from_millis(999);

const LATENCY_BIGGER_THAN_ALLOWED_TOPIC2: Duration = Duration::from_millis(100);
const PERIOD_SMALLER_THAN_ALLOWED_TOPIC2: Duration = Duration::from_millis(50);

async fn publish_frequency_violation_qos_hb(publisher: Publisher<QosHeartbeat>) -> SdvResult<()> {
    loop {
        let now = SystemTime::now();
        publisher.publish(&QosHeartbeat {
            timestamp: MessageField(Some(Box::new(now.into()))),
            data_timestamp: MessageField(Some(Box::new((now - ARBITRARY_LATENCY_TOPIC1).into()))),
            ..Default::default()
        })?;
        tokio::time::sleep(PERIOD_BIGGER_THAN_ALLOWED_TOPIC1).await;
    }
}

async fn publish_latency_violation_qos_hb(publisher: Publisher<QosHeartbeat>) -> SdvResult<()> {
    loop {
        let now = SystemTime::now();
        publisher.publish(&QosHeartbeat {
            timestamp: MessageField(Some(Box::new(now.into()))),
            data_timestamp: MessageField(Some(Box::new(
                (now - LATENCY_BIGGER_THAN_ALLOWED_TOPIC2).into(),
            ))),
            ..Default::default()
        })?;
        tokio::time::sleep(PERIOD_SMALLER_THAN_ALLOWED_TOPIC2).await;
    }
}

const PERIOD_SMALLER_THAN_ALLOWED_BY_ALIVENESS: Duration = Duration::from_millis(50);
async fn publish_aliveness_hb(publisher: Publisher<ServiceHeartbeat>) -> SdvResult<()> {
    loop {
        let now = SystemTime::now();
        publisher.publish(&ServiceHeartbeat {
            timestamp: MessageField(Some(Box::new(now.into()))),
            ..Default::default()
        })?;
        tokio::time::sleep(PERIOD_SMALLER_THAN_ALLOWED_BY_ALIVENESS).await;
    }
}
