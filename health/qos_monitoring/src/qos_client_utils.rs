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

//! Util functions, to simplify bundle side setup, when using Qos Monitoring

use crate::Message;
use futures::stream;
use futures::Stream;
use futures::StreamExt;
use health_api::qos_heartbeat::QosHeartbeat;
use log::debug;
use sdv_mw_clientlib::create_observer;
use sdv_mw_clientlib::create_publisher;
use sdv_mw_clientlib::create_registration_event_stream;
use sdv_mw_clientlib::PublisherDescriptor;
use sdv_mw_clientlib::SubscriberDescriptor;
use sdv_mw_rs_comms::Availability;
use sdv_mw_rs_comms::Publisher;
use sdv_mw_rs_comms::SubscribeOptions;
use sdv_mw_rs_sdv_comms::SdvComms;
use sdv_status_rs::SdvResult;
use std::future;
use std::sync::Arc;
use tap::Pipe;

pub enum QosMonitoringEvent<M> {
    TopicAvailable(Publisher<QosHeartbeat>),
    MessageReceived(M),
    TopicUnavailable,
}

pub async fn setup_qos_monitoring<MonitoredMessage: Message + Send + Unpin + 'static>(
    comms: SdvComms,
    subscribe_options: SubscribeOptions,
    sub_descriptor: &'static SubscriberDescriptor<MonitoredMessage>,
    qos_hb_pub_descriptor: &'static PublisherDescriptor<QosHeartbeat>,
) -> SdvResult<
    Box<
        dyn Stream<Item = SdvResult<QosMonitoringEvent<MonitoredMessage>>> + Send + Unpin + 'static,
    >,
> {
    let registration_stream = create_registration_event_stream(&comms, sub_descriptor).await?;
    let shared = Arc::new((comms, subscribe_options));

    let event_stream = stream::unfold(
        (
            registration_stream,
            Option::<
                Box<
                    dyn Stream<Item = SdvResult<QosMonitoringEvent<MonitoredMessage>>>
                        + Send
                        + Unpin
                        + 'static,
                >,
            >::None,
        ),
        move |(mut driver, mut current_inner)| {
            let shared = Arc::clone(&shared);
            async move {
                loop {
                    tokio::select! {
                        // BRANCH A: The Control Signal
                        // If the registration stream yields, we ALWAYS drop the old inner stream.
                        maybe_avail = driver.next() => {
                            match maybe_avail {
                                Some(availability) => {
                                    // By assigning a new value to current_inner,
                                    // the old observer_stream is Dropped and cancelled.
                                    current_inner = Some(build_inner_stream(
                                        availability,
                                        &shared.0,
                                        &shared.1,
                                        sub_descriptor,
                                        qos_hb_pub_descriptor
                                    ).await);

                                    // Loop to immediately poll the new inner.
                                    continue;
                                }
                                None => return None, // Driver closed, end the whole stream.
                            }
                        }

                        // BRANCH B: The Data Signal
                        // We only poll this if an inner stream actually exists.
                        Some(item) = async {
                            match current_inner.as_mut() {
                                Some(s) => s.next().await,
                                None => future::pending().await, // Wait for a driver event
                            }
                        } => {
                            // Yield the item to the consumer
                            return Some((item, (driver, current_inner)));
                        }
                    }
                }
            }
        },
    );

    Ok(Box::new(Box::pin(event_stream)))
}

/// Helper to construct the inner stream based on availability.
async fn build_inner_stream<MonitoredMessage: Message + Send + Unpin + 'static>(
    availability: Availability,
    comms: &SdvComms,
    sub_options: &SubscribeOptions,
    sub_desc: &'static SubscriberDescriptor<MonitoredMessage>,
    pub_desc: &'static PublisherDescriptor<QosHeartbeat>,
) -> Box<dyn Stream<Item = SdvResult<QosMonitoringEvent<MonitoredMessage>>> + Send + Unpin + 'static>
{
    match availability {
        Availability::Available => {
            let setup_res = async {
                // Note: for qos monitoring correctness, it is important to create the qos hb publication here.
                // That is, when monitored publication is detected as available.
                // Health monitor agent uses qos hb publication creation, to mark the start of the monitoring.
                // If qos hb publication registers here, 0 sent messages will correctly lead to a qos
                // violation report.
                let qos_hb_pub = create_publisher(comms, pub_desc).await?;
                let observer = create_observer(comms, sub_desc, sub_options)
                    .await?
                    .pipe(flatten_mw)
                    .map(|res| res.map(QosMonitoringEvent::MessageReceived));

                let first =
                    stream::once(future::ready(Ok(QosMonitoringEvent::TopicAvailable(qos_hb_pub))));
                Ok(first.chain(observer))
            }
            .await;

            match setup_res {
                Ok(s) => Box::new(s),
                Err(e) => Box::new(stream::once(future::ready(Err(e)))),
            }
        }
        Availability::Unavailable => {
            debug!("Received topic unavailable, mw clientlib stream.");
            Box::new(stream::once(future::ready(Ok(QosMonitoringEvent::TopicUnavailable))))
        }
    }
}

fn flatten_mw<T: Send>(
    s: impl Stream<Item = SdvResult<Vec<T>>> + Send + Unpin,
) -> impl Stream<Item = SdvResult<T>> + Send + Unpin {
    s.flat_map(|v| match v {
        Ok(v) => v.into_iter().map(Ok).pipe(stream::iter).left_stream(),
        Err(err) => Err(err).pipe(future::ready).pipe(stream::once).right_stream(),
    })
}
