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

use futures::stream;
use futures_util::Stream;
use futures_util::StreamExt;
use log::info;
use sdv::comms::dt::SubscriberOptions;
use sdv::comms::dt::SubscriberStream;
use sdv::comms::id::ServiceFqin;
use sdv::comms::sd::ServiceDiscoveryManager;
use sdv::comms::sd::ServiceUnitChangeEvent::Registered;
use sdv::comms::ContextRef;
use sdv::status::SdvResult;
use sdv_mw_rs_com_sdv_google_sample_someip_carla_someip_client::UnitType;
use someip_messages_catalog::carla_speed_pub::CarlaVehicleSpeed;
use std::future;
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
        .sdv_package_name("com.sdv.google.sample.someip")
        .service_bundle_name("CarlaSomeipClient")
        .service_instance_name("instance1")
        .build()
        .unwrap();
    let ctx = ContextRef::create(fqin);

    let job1 = tokio::spawn(async move { process_cli_to_carla_service(ctx).await });
    let job2 = tokio::spawn(async move { report_carla_vehicle_speed(ctx).await });

    let _ = job1.await;
    let _ = job2.await?;
    Ok(())
}

async fn process_cli_to_carla_service(_ctx: ContextRef) {
    // TODO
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
    let mut pub_events_stream = sd
        .subscribe_service_unit_change_by_type(
            &sdv_comms::sd::UnitType::builder()
                .set_service_bundle_name(CarlaVehicleSpeed::SERVICE_BUNDLE)
                .set_sdv_package_name(CarlaVehicleSpeed::PACKAGE)
                .set_unit_type_name(CarlaVehicleSpeed::TYPENAME)
                .build()?,
        )
        .await?;

    let sud = loop {
        let event = pub_events_stream.next().await;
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
