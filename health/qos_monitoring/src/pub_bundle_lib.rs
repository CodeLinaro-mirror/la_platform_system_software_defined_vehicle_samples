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
use log::info;
use protobuf::MessageField;
use qos_sample_protos::qos_monitored_fog_light_status::QosMonitoredFogLightStatus;
use qos_sample_protos::qos_monitored_gearbox_status::QosMonitoredGearboxStatus;
use sdv_lifecycle_client::register_service_bundle;
use sdv_mw_clientlib::create_publisher;
use sdv_mw_clientlib::PublisherDescriptor;
use sdv_mw_rs_com_android_sdv_sample_oem_health_qos_monitoring_qos_monitored_publisher_bundle::PublisherDescriptors;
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

register_service_bundle!(TopicPublishingBundle);
struct TopicPublishingBundle {
    context: ContextRef,
    runtime: Option<Runtime>,
}

impl ServiceBundle for TopicPublishingBundle {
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
    let (pub_gearbox_status, pub_left_fog_light_status, pub_right_fog_light_status) =
        get_mw_publishers(context).await?;
    let task1 = tokio::spawn(publish_gearbox_status_qos_monitored(pub_gearbox_status));
    let task2 =
        tokio::spawn(publish_left_fog_light_status_qos_monitored(pub_left_fog_light_status));
    let task3 =
        tokio::spawn(publish_right_fog_light_status_qos_monitored(pub_right_fog_light_status));

    task1
        .await
        .map_err(|_| SdvStatus::with_message(SdvStatusCode::Internal, "Tokio join error task1"))
        .flatten()?;
    task2
        .await
        .map_err(|_| SdvStatus::with_message(SdvStatusCode::Internal, "Tokio join error task2"))
        .flatten()?;

    task3
        .await
        .map_err(|_| SdvStatus::with_message(SdvStatusCode::Internal, "Tokio join error task3"))
        .flatten()?;

    Ok(())
}

async fn get_mw_publishers(
    context: ContextRef,
) -> SdvResult<(
    Publisher<QosMonitoredGearboxStatus>,
    Publisher<QosMonitoredFogLightStatus>,
    Publisher<QosMonitoredFogLightStatus>,
)> {
    let mw_comms = SdvComms { context };

    let pub1 = create_publisher::<PublisherDescriptor<QosMonitoredGearboxStatus>>(
        &mw_comms,
        PublisherDescriptors::<QosMonitoredGearboxStatus>::GEARBOX_STATUS,
    )
    .await?;
    let pub2 = create_publisher::<PublisherDescriptor<QosMonitoredFogLightStatus>>(
        &mw_comms,
        PublisherDescriptors::<QosMonitoredFogLightStatus>::LEFT_FOG_LIGHT_STATUS,
    )
    .await?;
    let pub3 = create_publisher::<PublisherDescriptor<QosMonitoredFogLightStatus>>(
        &mw_comms,
        PublisherDescriptors::<QosMonitoredFogLightStatus>::RIGHT_FOG_LIGHT_STATUS,
    )
    .await?;

    Ok((pub1, pub2, pub3))
}

const PERIOD_BIGGER_THAN_ALLOWED_FOR_LEFT_FOG_LIGHT: Duration = Duration::from_millis(200);
const PERIOD_SMALLER_THAN_ALLOWED_FOR_RIGHT_FOG_LIGHT: Duration = Duration::from_millis(50);
const PERIOD_SMALLER_THAN_ALLOWED_GEARBOX: Duration = Duration::from_millis(50);

async fn publish_left_fog_light_status_qos_monitored(
    publisher: Publisher<QosMonitoredFogLightStatus>,
) -> SdvResult<()> {
    loop {
        let now = SystemTime::now();
        publisher.publish(&QosMonitoredFogLightStatus {
            timestamp: MessageField(Some(Box::new(now.into()))),
            status: 0i32,
            ..Default::default()
        })?;
        tokio::time::sleep(PERIOD_BIGGER_THAN_ALLOWED_FOR_LEFT_FOG_LIGHT).await;
    }
}

async fn publish_right_fog_light_status_qos_monitored(
    publisher: Publisher<QosMonitoredFogLightStatus>,
) -> SdvResult<()> {
    loop {
        let now = SystemTime::now();
        publisher.publish(&QosMonitoredFogLightStatus {
            timestamp: MessageField(Some(Box::new(now.into()))),
            status: 0i32,
            ..Default::default()
        })?;
        tokio::time::sleep(PERIOD_SMALLER_THAN_ALLOWED_FOR_RIGHT_FOG_LIGHT).await;
    }
}

async fn publish_gearbox_status_qos_monitored(
    publisher: Publisher<QosMonitoredGearboxStatus>,
) -> SdvResult<()> {
    loop {
        let now = SystemTime::now();
        publisher.publish(&QosMonitoredGearboxStatus {
            timestamp: MessageField(Some(Box::new(now.into()))),
            status: 0i32,
            ..Default::default()
        })?;
        tokio::time::sleep(PERIOD_SMALLER_THAN_ALLOWED_GEARBOX).await;
    }
}
