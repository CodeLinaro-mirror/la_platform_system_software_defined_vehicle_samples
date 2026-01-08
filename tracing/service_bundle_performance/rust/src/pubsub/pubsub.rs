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

use futures::StreamExt;
use log::debug;
use sdv_comms::dt::Publisher;
use sdv_comms::dt::{SubscriberOptions, SubscriberStream};
use sdv_comms::sd::{
    PublisherUnitMetadata, ServiceDiscoveryManager, UnitMetadata, UnitRegistrationArgs, UnitType,
};
use sdv_comms::ContextRef;
use sdv_lifecycle_client::service_bundle::ServiceBundle;
use sdv_mw_rs_comms::codec::{decode, encode};
use sdv_status_rs::{SdvResult, SdvStatus, SdvStatusCode};
use std::str::FromStr;
use std::thread;
use std::time::Duration;
use tokio_util::sync::CancellationToken;

pub struct PubsubServiceBundle {
    context: ContextRef,
    cancellation_token: Option<CancellationToken>,
}

impl ServiceBundle for PubsubServiceBundle {
    fn new(context: ContextRef) -> PubsubServiceBundle {
        sdv_tracing::init_tracing();
        PubsubServiceBundle { context, cancellation_token: None }
    }

    fn on_start(&mut self) {
        debug!("Starting {}.", self.context.get_self_fqin());

        let context = self.context;
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        let Ok(runtime) = tokio::runtime::Builder::new_current_thread().enable_time().build()
        else {
            panic!("Failed to start the runtime!");
        };
        let _ = std::thread::spawn(move || {
            runtime.block_on(async move {
                                let res = tokio::select! {
                    res = execution_thread(context) => res,
                    () = cancellation_token.cancelled() => Err(SdvStatus::new(SdvStatusCode::Cancelled)),
                };
                debug!("Service bundle loop stopped: {res:?}.");
            });
            drop(runtime);
        });
    }

    fn on_stop(&mut self) {
        debug!("Stopping {}.", self.context.get_self_fqin());
    }
}

impl Drop for PubsubServiceBundle {
    fn drop(&mut self) {
        debug!("drop() called");
    }
}

// Creates a new message and encode it.
// Returns the byte buffer length.
#[tracing::instrument(fields(msg))]
fn get_message_size() -> usize {
    let proto_msg = sdv_test_messages::create_repeated_nested_test_message();
    let byte_msg = encode(&proto_msg);
    match byte_msg {
        Ok(msg) => msg.len(),
        _ => 0,
    }
}

#[tracing::instrument(skip(context))]
async fn create_publisher(
    context: ContextRef,
    message_size: u32,
    queue_size: u32,
) -> SdvResult<Publisher> {
    let fqin = context.get_self_fqin();
    let unit_type_string = format!(
        "{}.{}#{}",
        fqin.get_sdv_package_name(),
        fqin.get_service_bundle_name(),
        "TracingPerformanceTestTopic"
    );
    let unit_type = UnitType::from_str(unit_type_string.as_str()).expect("Unit Type failed");
    let unit_name = "tracing-performance-publisher".to_string();

    let mut unit_registration_args = UnitRegistrationArgs::new();
    unit_registration_args.set_unit_type(&unit_type);
    unit_registration_args.set_unit_name(&unit_name);
    let mut publisher_metadata = PublisherUnitMetadata::new();
    publisher_metadata.set_message_size(message_size);
    publisher_metadata.set_message_count(queue_size);
    unit_registration_args.set_unit_metadata(&UnitMetadata::Publisher(publisher_metadata));

    let create_publisher_span = tracing::info_span!("Publisher::create").entered();
    let publisher = Publisher::create(context, unit_registration_args).await;
    create_publisher_span.exit();

    publisher
}

#[tracing::instrument(skip(context))]
async fn create_subscription(context: ContextRef) -> SdvResult<SubscriberStream> {
    let fqin = context.get_self_fqin();
    let unit_type = UnitType::from_str(
        format!(
            "{}.{}#{}",
            fqin.get_sdv_package_name(),
            fqin.get_service_bundle_name(),
            "TracingPerformanceTestTopic"
        )
        .as_str(),
    )?;

    let sd = ServiceDiscoveryManager::new(context);
    let mut service_units = sd.list_units_by_type(&unit_type);
    let service_unit = service_units.next().await.expect("No ServiceUnits found");
    let unit_identifier = service_unit.get_unit_identifier();
    let options = SubscriberOptions { fetch_last_message: false };
    let create_subscriber_span = tracing::info_span!("SubscriberStream::create").entered();
    let subscriber = SubscriberStream::create(context, &unit_identifier, Duration::ZERO, options)
        .await
        .map_err(sdv_status_rs::derive!(
            SdvStatusCode::Internal,
            "SubscriberStream::create() failed!"
        ))?;
    create_subscriber_span.exit();

    Ok(subscriber)
}

#[tracing::instrument(skip(publisher, proto_msg))]
fn publish_message<T: protobuf::Message + std::fmt::Debug>(
    publisher: &Publisher,
    proto_msg: &T,
) -> SdvResult<()> {
    let span_encode = tracing::info_span!("encode(proto_msg)").entered();
    let publisher_msg = encode::<T>(proto_msg)?;
    span_encode.exit();

    let span_publish = tracing::info_span!("Publisher::write_messages").entered();
    let written = publisher.write_messages(&publisher_msg).map_err(sdv_status_rs::derive!(
        SdvStatusCode::Internal,
        "publisher.write_messages() failed!"
    ))?;
    span_publish.exit();
    if written != 1 {
        return Err(SdvStatus::with_message(
            SdvStatusCode::Internal,
            format!("publisher.write_messages() returns {written}, expected 1."),
        ));
    }
    Ok(())
}

#[tracing::instrument(skip(incoming_byte_buffer, proto_msg))]
fn compare_messages<T: protobuf::Message + std::fmt::Debug>(
    incoming_byte_buffer: &[u8],
    proto_msg: &T,
) -> SdvResult<()> {
    let span_decode = tracing::info_span!("decode(incoming_byte_buffer)").entered();
    let proto_in = decode::<T>(incoming_byte_buffer)?;
    span_decode.exit();

    let span_compare = tracing::info_span!("compare_proto").entered();
    if proto_in != *proto_msg {
        return Err(SdvStatus::with_message(
            SdvStatusCode::DataLoss,
            "proto in is not equal to proto out",
        ));
    }
    span_compare.exit();

    Ok(())
}

async fn execution_thread(context: ContextRef) -> SdvResult<()> {
    // create a message once to get the correct message size
    let msg_size = get_message_size();
    let queue_size: u32 = 8;
    let publisher: Publisher = create_publisher(context, msg_size as u32, queue_size)
        .await
        .expect("Publisher creation failed");
    let mut subscriber: SubscriberStream =
        create_subscription(context).await.expect("SubscriptionStream creation failed");
    for i in 0..10000 {
        debug!("Publishing message {i}");
        let span_iteration = tracing::info_span!("Create/Pub/Sub Iteration").entered();
        let proto_out = sdv_test_messages::create_repeated_nested_test_message();

        publish_message(&publisher, &proto_out)?;

        let span_await_next = tracing::info_span!("SubscriberStream::next().await").entered();
        let msg = subscriber.next().await.unwrap();
        span_await_next.exit();
        match msg {
            Ok((messages_read, data)) => {
                assert_eq!(messages_read, 1);
                assert_eq!(data.len(), msg_size);
                compare_messages(&data, &proto_out)?;
            }
            Err(e) => {
                panic!("{}", e);
            }
        }
        span_iteration.exit();
        debug!("Received message");
        thread::sleep(std::time::Duration::from_millis(1));
    }

    Ok(())
}
