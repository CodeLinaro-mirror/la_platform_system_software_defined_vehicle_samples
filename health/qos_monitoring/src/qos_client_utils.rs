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

use crate::Message;
use futures::stream;
use futures::Stream;
use futures::StreamExt;
use health_api::qos_heartbeat::QosHeartbeat;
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
    let shared = Arc::new((comms, subscribe_options));
    let registration_shared = Arc::clone(&shared);
    let registration_stream =
        create_registration_event_stream(&registration_shared.0, sub_descriptor).await?;

    let event_stream = registration_stream
        .then(move |availability| {
            let shared = Arc::clone(&shared);
            async move {
                let (comms, sub_options) = &*shared;
                match availability {
                    Availability::Available => {
                        let qos_hb_pub = create_publisher::<PublisherDescriptor<QosHeartbeat>>(
                            comms,
                            qos_hb_pub_descriptor,
                        )
                        .await?;
                        let first_event = Ok(QosMonitoringEvent::TopicAvailable(qos_hb_pub));

                        let observer_stream = create_observer::<
                            SubscriberDescriptor<MonitoredMessage>,
                        >(
                            comms, sub_descriptor, sub_options
                        )
                        .await?
                        .pipe(flatten_mw)
                        .map(|res| res.map(QosMonitoringEvent::MessageReceived));

                        Ok(stream::once(future::ready(first_event))
                            .chain(observer_stream)
                            .left_stream())
                    }
                    Availability::Unavailable => {
                        Ok(stream::once(future::ready(Ok(QosMonitoringEvent::TopicUnavailable)))
                            .right_stream())
                    }
                }
            }
        })
        .map(|res| match res {
            Ok(s) => s.left_stream(),
            Err(e) => stream::once(future::ready(Err(e))).right_stream(),
        })
        .flatten();

    Ok(Box::new(Box::pin(event_stream)))
}

fn flatten_mw<T: Send>(
    s: impl Stream<Item = SdvResult<Vec<T>>> + Send + Unpin,
) -> impl Stream<Item = SdvResult<T>> + Send + Unpin {
    s.flat_map(|v| match v {
        Ok(v) => v.into_iter().map(Ok).pipe(stream::iter).left_stream(),
        Err(err) => Err(err).pipe(future::ready).pipe(stream::once).right_stream(),
    })
}
