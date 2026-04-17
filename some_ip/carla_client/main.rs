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
//! SOME/IP sample publisher and server for CUJ_CORE-23.

use anyhow::anyhow;
use futures::stream;
use futures_util::Stream;
use futures_util::StreamExt;
use log::error;
use log::info;
use protobuf::Message;
use sdv::comms::dt::SubscriberOptions;
use sdv::comms::dt::SubscriberStream;
use sdv::comms::id::ServiceFqin;
use sdv::comms::rpc::Client;
use sdv::comms::rpc::ClientOptions;
use sdv::comms::sd::ServiceDiscoveryManager;
use sdv::comms::sd::ServiceUnitChangeEvent::Registered;
use sdv::comms::ContextRef;
use sdv::status::SdvResult;
use sdv_mw_rs_com_android_sdv_sample_someip_carla_someip_client::UnitType;
use someip_messages_catalog::carla_rpc::CarlaCommand;
use someip_messages_catalog::carla_rpc::CarlaResponse;
use someip_messages_catalog::carla_speed_pub::CarlaVehicleSpeed;
use std::future;
use std::io;
use std::time::Duration;
use tap::Pipe;

const LOG_TAG: &str = "someip_carla_client";

#[tokio::main]
async fn main() -> anyhow::Result<()> {
    binder::ProcessState::start_thread_pool();
    sdv_comms::wait_for_agents()?;
    sdv_tracing::init_tracing();
    sdv_log::init_logger(LOG_TAG)?;

    let fqin = ServiceFqin::builder()
        .sdv_vm_name("ignored")
        .sdv_package_name("com.android.sdv.sample.someip")
        .service_bundle_name("CarlaSomeipClient")
        .service_instance_name("instance1")
        .build()
        .unwrap();
    let ctx = ContextRef::create(fqin);

    let job1 = tokio::task::spawn(async move { process_cli_to_carla_service(ctx).await });
    let job2 = tokio::task::spawn(async move { report_carla_vehicle_speed(ctx).await });

    tokio::select! {
        val = job1 => error!("job1 unexpectedly completed with: {:?}", val),
        val = job2 => error!("job2 unexpectedly completed with: {:?}", val),
    }
    Ok(())
}

#[allow(dead_code)]
#[derive(Debug)]
struct CarlaCLICommand(&'static str, u32); /* (name,command_id) */
const CARLA_COMMANDS: [CarlaCLICommand; 2] =
    [CarlaCLICommand("toggle_fog", 0), CarlaCLICommand("toggle_all_doors_opened_closed", 1)];

/// blocks thread as waits for user input.
async fn process_cli_to_carla_service(ctx: ContextRef) -> anyhow::Result<()> {
    let carla_client = get_carla_client(ctx).await?;

    loop {
        let command_id = tokio::task::spawn_blocking(|| {
            let stdin = io::stdin();
            println!("CARLA sim CLI. Input command ID and press [Enter].");
            println!("Available commands: {:#?}", CARLA_COMMANDS);
            let mut buffer = String::new();
            stdin.read_line(&mut buffer)?;
            let command_id = str::parse::<u32>(buffer.trim())?;
            if !CARLA_COMMANDS.into_iter().any(|c| c.1 == command_id) {
                Err(anyhow!("Not a valid command. Try again."))
            } else {
                Ok(command_id)
            }
        })
        .await
        .unwrap();
        let command_id = if let Ok(c) = command_id {
            c
        } else {
            println!("Bad input: {:?}. Try again.", command_id);
            continue;
        };
        let res = send_carla_command(&carla_client, command_id).await;
        println!("Result of command_id = {}: {:?}", command_id, res);
    }
}

async fn send_carla_command(client: &Client, command_id: u32) -> anyhow::Result<CarlaResponse> {
    let payload = CarlaCommand { command_id, ..CarlaCommand::default() };
    let payload = payload.write_to_bytes()?;
    let response = client.unary_call("RequestGeneric", &payload).await?;
    CarlaResponse::parse_from_bytes(&response)?.pipe(Ok)
}

async fn get_carla_client(ctx: ContextRef) -> anyhow::Result<Client> {
    let sd = ServiceDiscoveryManager::new(ctx);
    let mut carla_rpc_registration_stream = sd
        .subscribe_service_unit_change_by_type(
            &sdv_comms::sd::UnitType::builder()
                /* Check SOME/IP mapping for unit type definition */
                .set_service_bundle_name("SomeIpBroker")
                .set_sdv_package_name("com.android.sdv.someip")
                .set_unit_type_name("CarlaService")
                .build()?,
        )
        .await?;

    let sud = loop {
        let event = carla_rpc_registration_stream.next().await;
        let event = event.unwrap();
        if let Registered(sud) = event {
            info!("Found CarlaService service unit definition!");
            break sud;
        }
    };

    let server_identifier = sud.get_unit_identifier();

    Client::create(ctx, server_identifier, &ClientOptions::default()).await?.pipe(Ok)
}

async fn report_carla_vehicle_speed(ctx: ContextRef) -> SdvResult<()> {
    let speed = get_carla_speed_stream(ctx).await?;
    println!("Starting to collect Carla Speed publication. use 'adb logcat | grep someip_carla_client' to observe.");
    speed
        .for_each(async |s| {
            info!("Carla speed: {s:?}");
        })
        .await;
    Ok(())
}

async fn get_carla_speed_stream(
    ctx: ContextRef,
) -> SdvResult<impl Stream<Item = SdvResult<CarlaVehicleSpeed>> + Send> {
    let sd = ServiceDiscoveryManager::new(ctx);
    let mut carla_pub_registration_stream = sd
        .subscribe_service_unit_change_by_type(
            &sdv_comms::sd::UnitType::builder()
                .set_service_bundle_name(CarlaVehicleSpeed::SERVICE_BUNDLE)
                .set_sdv_package_name(CarlaVehicleSpeed::PACKAGE)
                .set_unit_type_name(CarlaVehicleSpeed::TYPENAME)
                .build()?,
        )
        .await?;

    let sud = loop {
        let event = carla_pub_registration_stream.next().await;
        let event = event.unwrap();
        if let Registered(sud) = event {
            info!("Found CarlaVehicleSpeed service unit definition!");
            break sud;
        }
    };

    let untyped_stream = SubscriberStream::create(
        ctx,
        &sud.get_unit_identifier(),
        Duration::ZERO,
        SubscriberOptions { fetch_last_message: true },
    )
    .await?;

    sdv::mw::observe::<CarlaVehicleSpeed>(Box::pin(untyped_stream))
        .flat_map(|v| match v {
            Ok(v) => v.into_iter().map(Ok).pipe(stream::iter).left_stream(),
            Err(err) => Err(err).pipe(future::ready).pipe(stream::once).right_stream(),
        })
        .pipe(Ok)
}
