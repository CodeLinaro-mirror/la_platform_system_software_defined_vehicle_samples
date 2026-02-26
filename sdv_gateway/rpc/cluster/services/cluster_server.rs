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

//!  Cluster Server

use com_android_sdv_samples_gateway_cluster_cluster_rpc::Interface as Cluster;
use log::info;
use sdv_log::init_logger;
use sdv_mw_rs_com_android_sdv_samples_gateway_cluster_server::ClusterServer;
use std::cmp::Ordering;
use std::sync::Mutex;

use sdv::comms::id::ServiceFqin;
use sdv::comms::ContextRef;
use sdv::mw::SdvComms;

use stable_sample_cluster_proto::cluster::{
    DrivingState, DrivingStateResponse, HealthCheckState, HealthCheckStateResponse, OilLevel,
};
use std::future;
use std::sync::Arc;

static LOG_TAG: &str = "cluster_server";

#[tokio::main]
async fn main() {
    init_logger(LOG_TAG).unwrap();

    let sdv_comms = SdvComms { context: create_context() };
    let _service = ClusterServer::new(Arc::new(sdv_comms), (Arc::new(ClusterImpl::new()),))
        .await
        .expect("Unable to register Cluster server");

    info!("Cluster server service bundle started.");

    future::pending::<()>().await;
}

struct ClusterImpl {
    driving_state: Mutex<i32>,
    engine_temperature: Arc<Mutex<i32>>,
    coolant_level: Arc<Mutex<u32>>,
    fuel_level: Arc<Mutex<u32>>,
}

impl ClusterImpl {
    fn new() -> Self {
        ClusterImpl {
            driving_state: Mutex::new(0),
            engine_temperature: Arc::new(Mutex::new(0)),
            coolant_level: Arc::new(Mutex::new(100)),
            fuel_level: Arc::new(Mutex::new(90)),
        }
    }

    fn get_driving_state_enum(driving_state: i32) -> DrivingState {
        match driving_state - 1 {
            0 => DrivingState::DRIVING_STATE_PARK,
            1 => DrivingState::DRIVING_STATE_REVERSE,
            2 => DrivingState::DRIVING_STATE_NEUTRAL,
            3 => DrivingState::DRIVING_STATE_DRIVE,
            4 => DrivingState::DRIVING_STATE_LOW,
            _ => DrivingState::DRIVING_STATE_UNKNOWN,
        }
    }
}

#[async_trait::async_trait]
impl Cluster for ClusterImpl {
    async fn GetDrivingState(
        &self,
        fqin: ServiceFqin,
        _request: &protobuf::well_known_types::empty::Empty,
    ) -> sdv::status::SdvResult<DrivingStateResponse> {
        info!(
            "Received request for UpdateDrivingState method from Bundle {}",
            fqin.get_service_bundle_name()
        );

        let mut driving_state = self.driving_state.lock().unwrap();
        *driving_state = (*driving_state + 1) % 6;

        let driving_state_curr = ClusterImpl::get_driving_state_enum(*driving_state);

        // Create the response
        let response =
            DrivingStateResponse { driving_state: driving_state_curr.into(), ..Default::default() };

        info!("Cluster server set driving state to {:?}", driving_state_curr);

        Ok(response)
    }

    async fn GetHealthCheckState(
        &self,
        fqin: ServiceFqin,
        _request: &protobuf::well_known_types::empty::Empty,
    ) -> sdv::status::SdvResult<HealthCheckStateResponse> {
        info!(
            "Received request for GetHealthCheckState method from Bundle {}",
            fqin.get_service_bundle_name()
        );

        let driving_state = self.driving_state.lock().unwrap();
        let driving_state_curr = ClusterImpl::get_driving_state_enum(*driving_state);
        info!("GetHealthCheckState driving_state is {:?}", driving_state_curr);

        if driving_state_curr == DrivingState::DRIVING_STATE_PARK {
            let mut new_health_check_state = HealthCheckState::default();

            let mut engine_temp = self.engine_temperature.lock().unwrap();
            *engine_temp = (*engine_temp + 1) % 200;

            let mut coolant = self.coolant_level.lock().unwrap();
            *coolant = match coolant.cmp(&0) {
                Ordering::Greater => *coolant - 1,
                _ => 100,
            };

            let mut fuel = self.fuel_level.lock().unwrap();
            *fuel = match fuel.cmp(&0) {
                Ordering::Greater => *fuel - 1,
                _ => 90,
            };

            let oil_level_int = (*engine_temp / 50) % 3; // Deterministic oil level based on engine temp
            let new_oil_level: OilLevel = match oil_level_int {
                0 => OilLevel::OIL_LEVEL_LOW,
                1 => OilLevel::OIL_LEVEL_MEDIUM,
                2 => OilLevel::OIL_LEVEL_MAX,
                _ => unreachable!(), // This should never happen with the modulo operation
            };

            new_health_check_state.engine_temperature = *engine_temp;
            new_health_check_state.oil_level = new_oil_level.into();
            new_health_check_state.coolant_level = *coolant;
            new_health_check_state.fuel_level = *fuel;

            info!(
                "Cluster server set engine temperature to {}",
                new_health_check_state.engine_temperature
            );
            info!("Cluster server set oil level to {:?}", new_health_check_state.oil_level);
            info!("Cluster server set coolant level to {}%", new_health_check_state.coolant_level);
            info!("Cluster server set fuel level to {}%", new_health_check_state.fuel_level);

            let response = HealthCheckStateResponse {
                health_check_state: Some(new_health_check_state).into(),
                valid: true,
                message: "Successfully performed health check".to_string(),
                ..Default::default()
            };

            Ok(response)
        } else {
            // Create the response for the "not parked" case
            let response = HealthCheckStateResponse {
                valid: false,
                message: "Can't perform health check while vehicle is not parked".to_string(),
                ..Default::default()
            };
            Ok(response)
        }
    }
}

fn create_context() -> ContextRef {
    let fqin = ServiceFqin::builder()
        .sdv_vm_name("vm")
        .sdv_package_name("com.android.sdv.samples.gateway")
        .service_bundle_name("ClusterServer")
        .service_instance_name("default")
        .build()
        .unwrap();

    ContextRef::create(fqin)
}
