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

use crate::qos_client_utils::setup_qos_monitoring;
use crate::qos_client_utils::QosMonitoringEvent;
use futures::StreamExt;
use health_api::health_topic::ServiceHeartbeat;
use health_api::qos_heartbeat::QosHeartbeat;
use log::debug;
use log::error;
use log::info;
use protobuf::Message;
use protobuf::MessageField;
use qos_sample_protos::qos_monitored_fog_light_status::QosMonitoredFogLightStatus;
use qos_sample_protos::qos_monitored_gearbox_status::QosMonitoredGearboxStatus;
use sdv_lifecycle_client::register_service_bundle;
use sdv_mw_clientlib::create_publisher;
use sdv_mw_clientlib::PublisherDescriptor;
use sdv_mw_rs_com_android_sdv_sample_oem_health_qos_monitoring_qos_monitored_subscriber_bundle::PublisherDescriptors;
use sdv_mw_rs_com_android_sdv_sample_oem_health_qos_monitoring_qos_monitored_subscriber_bundle::SubscriberDescriptors;
use sdv_mw_rs_comms::Publisher;
use sdv_mw_rs_comms::SubscribeOptions;
use sdv_mw_rs_sdv_comms::SdvComms;
use sdv_status_rs::SdvResult;
use std::mem;
use std::time::Duration;
use std::time::SystemTime;
use tokio::runtime::Builder;
use tokio::runtime::Runtime;

mod qos_client_utils;

register_service_bundle!(QosMonitoredSubscriberBundle);
struct QosMonitoredSubscriberBundle {
    context: ContextRef,
    runtime: Option<Runtime>,
}

impl ServiceBundle for QosMonitoredSubscriberBundle {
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
    let task1 = tokio::spawn(receive_left_fog_light_status_and_signal_qos(context));
    let task2 = tokio::spawn(receive_right_fog_light_status_and_signal_qos(context));
    let task3 = tokio::spawn(receive_gearbox_status_and_signal_qos(context));
    let task4 = tokio::spawn(publish_aliveness_hb(context));

    tokio::select! {
        val = task1 => error!("task1 unexpectedly completed with: {:?}", val),
        val = task2 => error!("task2 unexpectedly completed with: {:?}", val),
        val = task3 => error!("task3 unexpectedly completed with: {:?}", val),
        val = task4 => error!("task4 unexpectedly completed with: {:?}", val),
    }

    Ok(())
}

async fn receive_left_fog_light_status_and_signal_qos(context: ContextRef) -> SdvResult<()> {
    let comms = SdvComms { context };
    let sub_options = SubscribeOptions::builder().build()?;
    let mut events = setup_qos_monitoring(
        comms,
        sub_options,
        SubscriberDescriptors::<QosMonitoredFogLightStatus>::LEFT_FOG_LIGHT_STATUS,
        PublisherDescriptors::<QosHeartbeat>::QOS_HB_LEFT_FOG_LIGHT_STATUS,
    )
    .await?;

    let mut qos_hb_pub: Option<Publisher<QosHeartbeat>> = None;

    while let Some(event) = events.next().await {
        let event = match event {
            Ok(e) => e,
            Err(e) => {
                error!("Detected err on qos monitored message stream: {:?}", e);
                continue;
            }
        };
        match event {
            QosMonitoringEvent::TopicAvailable(new_qos_hb_pub) => {
                qos_hb_pub = Some(new_qos_hb_pub);
            }
            QosMonitoringEvent::MessageReceived(msg) => {
                debug!("Received left fog light status message");
                // Insert business logic here: use msg
                // ...

                // also publish qos hb, using timestamp in msg:
                let now = SystemTime::now();
                if let Some(pub_handle) = &qos_hb_pub {
                    pub_handle.publish(&QosHeartbeat {
                        timestamp: MessageField(Some(Box::new(now.into()))),
                        data_timestamp: msg.timestamp,
                        ..Default::default()
                    })?;
                }
            }
            QosMonitoringEvent::TopicUnavailable => {
                info!(" Left fog light status topic unavailable!");
                // Decide whether to drop qos heartbeat publisher here.
                // If dropped, qos monitoring is deregistered
                // If kept, qos monitoring is still active, and lack of messages received will trigger a qos violation report

                // Here, we expect topic to finish, so we drop the qos hb publisher
                let _ = qos_hb_pub.take();
            }
        }
    }

    Ok(())
}

async fn receive_right_fog_light_status_and_signal_qos(context: ContextRef) -> SdvResult<()> {
    let comms = SdvComms { context };
    let sub_options = SubscribeOptions::builder().build()?;
    let mut events = setup_qos_monitoring(
        comms,
        sub_options,
        SubscriberDescriptors::<QosMonitoredFogLightStatus>::RIGHT_FOG_LIGHT_STATUS,
        PublisherDescriptors::<QosHeartbeat>::QOS_HB_RIGHT_FOG_LIGHT_STATUS,
    )
    .await?;

    let mut qos_hb_pub: Option<Publisher<QosHeartbeat>> = None;

    while let Some(event) = events.next().await {
        let event = match event {
            Ok(e) => e,
            Err(e) => {
                error!("Detected err on qos monitored message stream: {:?}", e);
                continue;
            }
        };
        match event {
            QosMonitoringEvent::TopicAvailable(new_qos_hb_pub) => {
                qos_hb_pub = Some(new_qos_hb_pub);
            }
            QosMonitoringEvent::MessageReceived(msg) => {
                debug!("Received right fog light status message");
                // Insert business logic here: use msg
                // ...

                // also publish qos hb, using timestamp in msg:
                let now = SystemTime::now();
                if let Some(pub_handle) = &qos_hb_pub {
                    pub_handle.publish(&QosHeartbeat {
                        timestamp: MessageField(Some(Box::new(now.into()))),
                        data_timestamp: msg.timestamp,
                        ..Default::default()
                    })?;
                }
            }
            QosMonitoringEvent::TopicUnavailable => {
                info!(" Right fog light status topic unavailable!");
                // Decide whether to drop qos heartbeat publisher here.
                // If dropped, qos monitoring is deregistered
                // If kept, qos monitoring is still active, and lack of messages received will trigger a qos violation report

                // Here, we DO NOT EXPECT topic to finish, so we don't drop. A violation should be recorded
                // let _ = qos_hb_pub.take();
            }
        }
    }

    Ok(())
}

const LATENCY_BIGGER_THAN_ALLOWED_GEARBOX_TOPIC: Duration = Duration::from_millis(100);
async fn receive_gearbox_status_and_signal_qos(context: ContextRef) -> SdvResult<()> {
    let comms = SdvComms { context };
    let sub_options = SubscribeOptions::builder().build()?;
    let mut events = setup_qos_monitoring(
        comms,
        sub_options,
        SubscriberDescriptors::<QosMonitoredGearboxStatus>::GEARBOX_STATUS,
        PublisherDescriptors::<QosHeartbeat>::QOS_HB_GEARBOX_STATUS,
    )
    .await?;

    let mut qos_hb_pub: Option<Publisher<QosHeartbeat>> = None;

    while let Some(event) = events.next().await {
        let event = match event {
            Ok(e) => e,
            Err(e) => {
                error!("Detected err on qos monitored message stream: {:?}", e);
                continue;
            }
        };
        match event {
            QosMonitoringEvent::TopicAvailable(new_qos_hb_pub) => {
                qos_hb_pub = Some(new_qos_hb_pub);
            }
            QosMonitoringEvent::MessageReceived(msg) => {
                debug!("Received gearbox status message");
                // Insert business logic here: use msg
                // ...

                // also publish qos hb, using timestamp in msg:
                let now = SystemTime::now();
                let msg_timestamp: SystemTime = msg.timestamp.as_ref().cloned().unwrap().into();
                if let Some(pub_handle) = &qos_hb_pub {
                    pub_handle.publish(&QosHeartbeat {
                        timestamp: MessageField(Some(Box::new(now.into()))),
                        data_timestamp: MessageField(Some(Box::new(
                            (msg_timestamp - LATENCY_BIGGER_THAN_ALLOWED_GEARBOX_TOPIC).into(),
                        ))),
                        ..Default::default()
                    })?;
                }
            }
            QosMonitoringEvent::TopicUnavailable => {
                info!(" Gearbox status topic unavailable!");
                // Decide whether to drop qos heartbeat publisher here.
                // If dropped, qos monitoring is deregistered
                // If kept, qos monitoring is still active, and lack of messages received will trigger a qos violation report

                // Here, we expect gearbox topic to finish, so we drop the qos hb publisher
                let _ = qos_hb_pub.take();
            }
        }
    }

    Ok(())
}

const PERIOD_SMALLER_THAN_ALLOWED_BY_ALIVENESS: Duration = Duration::from_millis(50);
async fn publish_aliveness_hb(context: ContextRef) -> SdvResult<()> {
    let mw_comms = SdvComms { context };

    let aliveness_hb_pub = create_publisher::<PublisherDescriptor<ServiceHeartbeat>>(
        &mw_comms,
        PublisherDescriptors::<ServiceHeartbeat>::ARBITRARY_TOPIC,
    )
    .await?;
    loop {
        let now = SystemTime::now();
        aliveness_hb_pub.publish(&ServiceHeartbeat {
            timestamp: MessageField(Some(Box::new(now.into()))),
            ..Default::default()
        })?;
        tokio::time::sleep(PERIOD_SMALLER_THAN_ALLOWED_BY_ALIVENESS).await;
    }
}
