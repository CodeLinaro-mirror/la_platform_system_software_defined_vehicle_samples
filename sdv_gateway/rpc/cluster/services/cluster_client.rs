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

//!  Cluster Client

use com_android_sdv_samples_gateway_cluster_cluster_rpc::Client;
use log::info;
use sdv::comms::id::ServiceFqin;
use sdv::comms::ContextRef;
use sdv::mw::{ClientOptions, RpcClient, SdvComms, UnitName};
use sdv_log::init_logger;
use sdv_mw_rs_com_android_sdv_samples_gateway_cluster_client::ClusterClient;
use std::sync::Arc;

static LOG_TAG: &str = "cluster_client";

#[tokio::main]
async fn main() {
    init_logger(LOG_TAG).unwrap();

    let sdv_comms = SdvComms { context: create_context() };

    let service =
        ClusterClient::new(Arc::new(sdv_comms)).await.expect("ClusterClient should be created");

    info!("Cluster client service bundle started.");

    let client: Client = service
        .create_rpc_client(
            UnitName::builder()
                .package_name("com.android.sdv.samples.gateway")
                .bundle_name("ClusterServer")
                .service_unit_name(Client::DEFAULT_UNIT_NAME)
                .build()
                .unwrap(),
            ClientOptions::builder().timeout_in_sec(3).build().expect("invalid ClientOptions"),
        )
        .await
        .expect("Client should be created");

    call_and_log_cluster_methods(&client).await;
    call_and_log_cluster_methods(&client).await;
}

async fn call_and_log_cluster_methods(client: &Client) {
    let driving_state_response =
        client.GetDrivingState(&protobuf::well_known_types::empty::Empty::new()).await;

    info!("GetDrivingState: driving_state: {:?}.", driving_state_response.unwrap().driving_state,);

    let health_check_state_response =
        client.GetHealthCheckState(&protobuf::well_known_types::empty::Empty::new()).await;
    let health_check_state_response = health_check_state_response.unwrap();

    info!(
        "GetHealthCheckState: valid: {:?}, message: {:?}, engine_temperature:{:?}, oil_level:{:?}, fuel_level:{:?}, coolant_level:{:?}.",
        health_check_state_response.valid,
        health_check_state_response.message,
        health_check_state_response.health_check_state.engine_temperature,
        health_check_state_response.health_check_state.oil_level,
        health_check_state_response.health_check_state.fuel_level,
        health_check_state_response.health_check_state.coolant_level,
    );
}

fn create_context() -> ContextRef {
    let fqin = ServiceFqin::builder()
        .sdv_vm_name("vm")
        .sdv_package_name("com.android.sdv.samples.gateway")
        .service_bundle_name("ClusterClient")
        .service_instance_name("default")
        .build()
        .unwrap();

    ContextRef::create(fqin)
}
