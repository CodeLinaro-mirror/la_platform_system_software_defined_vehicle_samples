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

//!  Sunroof Client

use com_android_sdv_samples_gateway_sunroof_sunroof_rpc::Client;
use binder::Strong;
use binder_tokio::Tokio;
use google_sdv_service_discovery_common::aidl::google::sdv::service_discovery::common::UnitType::UnitType;
use google_sdv_service_discovery_discovery::aidl::google::sdv::service_discovery::discovery::IServiceDiscoveryAgent::{
    BpServiceDiscoveryAgent, IServiceDiscoveryAgent, IServiceDiscoveryAgentAsync
};
use log::{error, info};
use sdv::comms::id::ServiceFqin;
use sdv::comms::ContextRef;
use sdv::mw::{ClientOptions, SdvComms, UnitName};
use sdv_log::init_logger;
use sdv_mw_rs_com_android_sdv_samples_gateway_sunroof_client::SunroofClient;
use sdv_status_rs::{SdvResult, SdvStatus, SdvStatusCode};
use std::sync::Arc;

static LOG_TAG: &str = "sunroof_client";
static SUNROOF_PACKAGE_NAME: &str = "com.android.sdv.samples.gateway";

async fn get_service_discovery_agent() -> SdvResult<Strong<dyn IServiceDiscoveryAgentAsync<Tokio>>>
{
    let descriptor = <BpServiceDiscoveryAgent as IServiceDiscoveryAgent>::get_descriptor()
        .to_owned()
        + "/default";

    binder_tokio::wait_for_interface(&descriptor).await.map_err(|e| {
        SdvStatus::with_message(
            SdvStatusCode::Unavailable,
            format!("Failed to find IServiceDiscoveryAgent interface: {e}"),
        )
    })
}

#[tokio::main]
async fn main() -> SdvResult<()> {
    init_logger(LOG_TAG).unwrap();

    let sdv_comms = SdvComms { context: create_context() };

    let service =
        SunroofClient::new(Arc::new(sdv_comms)).await.expect("SunroofClient should be created");

    info!("Sunroof client service bundle started.");

    let service_discovery_agent = get_service_discovery_agent().await?;

    let service_unit_definitions = service_discovery_agent
        .listServiceUnitsByType(&UnitType {
            sdvPackageName: SUNROOF_PACKAGE_NAME.to_string(),
            serviceBundleName: "SunroofServer".to_string(),
            typeName: "sunroof.Sunroof".to_string(),
        })
        .await?;

    info!("Discovered {} Sunroof service units", service_unit_definitions.len());

    for service_unit_definition in service_unit_definitions {
        info!("Service unit: {:?}", &service_unit_definition);
        let fqin = service_unit_definition.identity.name;
        let client: Client = service
            .create_rpc_client(
                UnitName::builder()
                    .vm_name(fqin.sdvVmName)
                    .package_name(fqin.sdvPackageName)
                    .bundle_name(fqin.serviceBundleName)
                    .service_unit_name(service_unit_definition.serviceUnitName)
                    .build()
                    .unwrap(),
                ClientOptions::builder().timeout_in_sec(3).build().expect("invalid ClientOptions"),
            )
            .await
            .expect("Client should be created");

        call_and_log_sunroof_methods(&client).await;
    }

    Ok(())
}

async fn call_and_log_sunroof_methods(client: &Client) {
    let sunroof_state_response_result =
        client.GetSunroofState(&protobuf::well_known_types::empty::Empty::new()).await;

    match sunroof_state_response_result {
        Ok(sunroof_state_response) => {
            info!(
                "gRPC sample Sunroof client received: {:?} as the current Sunroof state",
                sunroof_state_response.sunroof_state
            );
        }
        Err(e) => {
            error!("Get Sunroof state failed with {e:?}");
        }
    };
}

fn create_context() -> ContextRef {
    let fqin = ServiceFqin::builder()
        .sdv_vm_name("vm")
        .sdv_package_name(SUNROOF_PACKAGE_NAME)
        .service_bundle_name("SunroofClient")
        .service_instance_name("default")
        .build()
        .unwrap();

    ContextRef::create(fqin)
}
