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

//!  Tpms Client

use com_android_sdv_samples_gateway_tpms_tpms_rpc::Client;
use log::info;
use sdv::comms::id::ServiceFqin;
use sdv::comms::ContextRef;
use sdv::mw::{ClientOptions, RpcClient, SdvComms, UnitName};
use sdv_log::init_logger;
use sdv_mw_rs_com_android_sdv_samples_gateway_tpms_client::TpmsClient;
use std::sync::Arc;

static LOG_TAG: &str = "tpms_client";

#[tokio::main]
async fn main() {
    init_logger(LOG_TAG).unwrap();

    let sdv_comms = SdvComms { context: create_context() };

    let service = TpmsClient::new(Arc::new(sdv_comms)).await.expect("TpmsClient should be created");

    info!("Tpms client service bundle started.");

    let client: Client = service
        .create_rpc_client(
            UnitName::builder()
                .package_name("com.android.sdv.samples.gateway")
                .bundle_name("TpmsServer")
                .service_unit_name(Client::DEFAULT_UNIT_NAME)
                .build()
                .unwrap(),
            ClientOptions::builder().timeout_in_sec(3).build().expect("invalid ClientOptions"),
        )
        .await
        .expect("Client should be created");

    call_and_log_tpms_methods(&client).await;
}

async fn call_and_log_tpms_methods(client: &Client) {
    let tpms_state_response =
        client.GetTpmsState(&protobuf::well_known_types::empty::Empty::new()).await;

    info!("GetTpmsState: tpms_state: {:?}.", tpms_state_response.unwrap().tpms_state);

    let low_tire_response =
        client.GetLowTires(&protobuf::well_known_types::empty::Empty::new()).await;

    info!("GetLowTires: tires: {:?}.", low_tire_response.unwrap().tires);
}

fn create_context() -> ContextRef {
    let fqin = ServiceFqin::builder()
        .sdv_vm_name("vm")
        .sdv_package_name("com.android.sdv.samples.gateway")
        .service_bundle_name("TpmsClient")
        .service_instance_name("default")
        .build()
        .unwrap();

    ContextRef::create(fqin)
}
