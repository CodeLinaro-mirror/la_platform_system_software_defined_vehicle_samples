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

//! A sample data tunnel subscriber that reads information about a car's remaining range.

use anyhow::Context;
use futures::StreamExt;
use log::{error, info, warn};
use protobuf::reflect::FileDescriptor;
use protobuf::reflect::MessageDescriptor;
use protobuf::MessageDyn;
use protobuf::{descriptor::FileDescriptorProto, Message};
use sdv_comms::dt::{SubscriberOptions, SubscriberStream};
use sdv_comms::id::ServiceFqin;
use sdv_comms::sd::{ServiceDiscoveryManager, ServiceUnitDefinition, UnitNameDiscoveryArgs};
use sdv_comms::ContextRef;
use sdv_status_rs::{derive, SdvResult, SdvStatusCode};
use std::str::FromStr;
use std::time::Duration;

const LOG_TAG: &str = "SdvRangeRemaining";

const SERVICE_FQIN: &str =
    "sdv-vm:com.android.sdv.sample.vsidl_vhal_proxy_integration.SdvRangeRemaining/instance";

const PACKAGE_NAME: &str = "com.android.sdv.sample.vhal_proxy_emulated";
const SERVICE_BUNDLE_NAME: &str = "VehicleService";
const UNIT_NAME: &str = "sdv-sample-vhal-proxy-range-remaining";
const FIELD_NAME: &str = ".com.android.sdv.sample.vsidl_vhal_proxy_integration.RangeRemaining";

#[tokio::main]
async fn main() -> anyhow::Result<()> {
    binder::ProcessState::start_thread_pool();

    // `wrapped_main` is used solely to make sure that any errors are logged via `error!` so that
    // they show up in logs.
    wrapped_main().await.inspect_err(|err| {
        error!("{err:?}");
    })
}

async fn create_sdv_subscriber(
    ctx: ContextRef,
) -> SdvResult<(SubscriberStream, ServiceUnitDefinition)> {
    let name_args = UnitNameDiscoveryArgs::new_builder()
        .set_sdv_package_name(PACKAGE_NAME)
        .set_service_bundle_name(SERVICE_BUNDLE_NAME)
        .set_service_unit_name(UNIT_NAME)
        .build()
        .map_err(derive!(SdvStatusCode::Internal, "UnitNameDiscoveryArgs::build() failed!"))?;
    let sud =
        ServiceDiscoveryManager::new(ctx).list_units_by_name(&name_args).collect::<Vec<_>>().await
            [0]
        .clone();
    let unit_identifier = sud.get_unit_identifier();
    let subscriber_stream = SubscriberStream::create(
        ctx,
        &unit_identifier,
        Duration::ZERO,
        SubscriberOptions { fetch_last_message: false },
    )
    .await?;
    Ok((subscriber_stream, sud))
}

fn read_length_delimited_proto(
    bytes: &[u8],
    message_descriptor: &MessageDescriptor,
) -> anyhow::Result<Box<dyn MessageDyn>> {
    info!("read_length_delimited_proto");
    let mut is = protobuf::CodedInputStream::from_bytes(bytes);
    let message_size = is
        .read_raw_varint32()
        .with_context(|| "Failed to read the size of the protobuf message.")?
        .into();
    is.push_limit(message_size)
        .with_context(|| "Failed to push the limit of the protobuf stream.")?;

    let message = message_descriptor
        .parse_from(&mut is)
        .with_context(|| "Failed to parse the protobuf message.")?;
    Ok(message)
}

async fn wrapped_main() -> anyhow::Result<()> {
    assert!(
        logger::init(
            logger::Config::default()
                .with_tag_on_device(LOG_TAG)
                .with_max_level(log::LevelFilter::Trace)
        ),
        "Logger was already initialized."
    );

    let fqin = ServiceFqin::from_str(SERVICE_FQIN)
        .with_context(|| format!("Failed to parse FQIN '{SERVICE_FQIN}'."))?;
    let ctx = ContextRef::create(fqin);

    let (mut subscriber, sud) = create_sdv_subscriber(ctx).await?;
    let message_size = subscriber.get_publisher_unit_metadata().get_message_size() as usize;
    let app_metadata = sud.get_application_metadata();
    let file_descriptor_proto = FileDescriptorProto::parse_from_bytes(app_metadata.as_slice())?;
    let file_descriptor = FileDescriptor::new_dynamic(file_descriptor_proto, &[])
        .expect("Failed to create FileDescriptor");
    let message_descriptor = file_descriptor
        .message_by_full_name(FIELD_NAME)
        .expect("Message type not found in descriptor");

    while let Some(parcel) = subscriber.next().await {
        let Ok((_count, buffer)) = parcel else {
            break;
        };

        if buffer.len() != message_size {
            warn!(
                "SubscriberStream returns a parcel with unexpected message size {}",
                buffer.len()
            );
        }

        match read_length_delimited_proto(&buffer, &message_descriptor) {
            Ok(msg) => {
                info!("Received the following protobuf message: {msg:?}");
            }
            Err(err) => error!("Failed to convert bytes to protobuf: {err:?}"),
        };
    }
    Ok(())
}
