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

#![allow(missing_docs)]

//! ConCal Sample Client

use com_android_sdv_concal_con_cal_registration_service_rpc::Client as RegistrationClient;
use com_android_sdv_concal_con_cal_update_service_rpc::Client as UpdateClient;
use concal_api::concal_registration_service::*;
use concal_api::concal_update_service::*;
use concal_api::config_override::config_override_key_value::Value;
use concal_api::config_override::{ConfigOverride, ConfigOverrideKeyValue};
use concal_api::configuration::{ConfigId, ConfigMetadata};
use concal_api::service_fqin::ServiceFqin as ProtoFqin;
use futures::StreamExt;
use log::info;
use protobuf::descriptor::FileDescriptorSet;
use protobuf::well_known_types::any::Any;
use protobuf::MessageFull;
use protobuf::{Message, MessageField};
use sdv::mw::ClientOptions;
use sdv::mw::RpcClient;
use sdv::mw::SdvComms;
use sdv::mw::UnitName;
use sdv_comms::id::ServiceFqin;
use sdv_comms::sd::ServiceUnitChangeEvent;
use sdv_comms::sd::{ServiceDiscoveryManager, UnitNameDiscoveryArgs};
use sdv_mw_rs_com_android_sdv_sample_oem_concal_sample_oem_con_cal_client_service_bundle::SampleOemConCalClientServiceBundle;
use sdvtestconcal_proto_rust::rear_view_camera::RearViewCamera;
use std::mem;
use std::sync::Arc;
use std::vec::Vec;
use tokio::runtime::Builder;
use tokio::runtime::Runtime;

pub struct ExampleConcalBundle {
    context: ContextRef,
    runtime: Option<Runtime>,
}

// Register the new service bundle.
sdv::lifecycle::register_service_bundle!(ExampleConcalBundle);

impl ServiceBundle for ExampleConcalBundle {
    fn new(context: ContextRef) -> ExampleConcalBundle {
        info!("Creating {}.", context.get_self_fqin());

        ExampleConcalBundle { context, runtime: None }
    }

    fn on_start(&mut self) {
        let fqin = self.context.get_self_fqin();
        info!("Starting {}.", fqin);

        let runtime = Builder::new_multi_thread()
            .worker_threads(4)
            .thread_name("tokio-pool")
            .enable_all()
            .build()
            .unwrap();
        let context = self.context;
        runtime.spawn(async move {
            let registration_client = setup_register_config_rpc(context).await;
            let update_client = setup_update_config_rpc(context).await;
            info!("Initialised MW ConCal RPC bindings.");

            sample_concal_main(fqin, registration_client, update_client).await
        });
        self.runtime = Some(runtime);
    }

    fn on_stop(&mut self) {
        info!("Stopping {}.", self.context.get_self_fqin());
        mem::take(&mut self.runtime).unwrap().shutdown_background();
    }
}

async fn setup_register_config_rpc(context: ContextRef) -> RegistrationClient {
    let sdv_comms = SdvComms { context };
    let sd = ServiceDiscoveryManager::new(context);
    let unit_name_args = UnitNameDiscoveryArgs::new_builder()
        .set_sdv_package_name("com.android.sdv.sample.oem.concal")
        .set_service_bundle_name("SampleOemConCalServiceBundle")
        .set_service_unit_name(RegistrationClient::DEFAULT_UNIT_NAME)
        .build()
        .unwrap();

    let mut unit_name_stream =
        sd.subscribe_service_unit_change_by_name(&unit_name_args).await.unwrap();
    while let Some(event) = unit_name_stream.next().await {
        if let ServiceUnitChangeEvent::Registered(sud) = event {
            let service_identity = sud.get_service_bundle_identity();
            let fqin = service_identity.get_fqin();
            if fqin.get_sdv_package_name() == "com.android.sdv.sample.oem.concal"
                && fqin.get_service_bundle_name() == "SampleOemConCalServiceBundle"
                && fqin.get_service_instance_name() == "default"
            {
                break;
            }
        }
    }

    let service_bundle =
        SampleOemConCalClientServiceBundle::new(Arc::new(sdv_comms)).await.unwrap();
    service_bundle
        .create_rpc_client::<RegistrationClient>(
            UnitName::builder()
                .package_name("com.android.sdv.sample.oem.concal")
                .bundle_name("SampleOemConCalServiceBundle")
                .service_unit_name(RegistrationClient::DEFAULT_UNIT_NAME)
                .build()
                .unwrap(),
            ClientOptions::default(),
        )
        .await
        .expect("Failed to create an RPC client")
}

async fn setup_update_config_rpc(context: ContextRef) -> UpdateClient {
    let service_bundle =
        SampleOemConCalClientServiceBundle::new(Arc::new(SdvComms { context })).await.unwrap();
    service_bundle
        .create_rpc_client::<UpdateClient>(
            UnitName::builder()
                .package_name("com.android.sdv.sample.oem.concal")
                .bundle_name("SampleOemConCalServiceBundle")
                .service_unit_name(UpdateClient::DEFAULT_UNIT_NAME)
                .build()
                .unwrap(),
            ClientOptions::default(),
        )
        .await
        .expect("Failed to create an RPC client")
}

async fn sample_concal_main(
    fqin: ServiceFqin,
    registration_client: RegistrationClient,
    update_client: UpdateClient,
) -> sdv::status::SdvResult<()> {
    let config = get_rear_view_camera_factory_config();
    let config_id = get_config_id(&fqin);

    // Configurable bundle flow:
    info!("Registering config:\n{config:#?}");
    register_config(&registration_client, &config_id, &config).await;
    let config = get_config(&registration_client, &config_id).await;
    info!("Retrieved configuration:\n{config:#?}");

    // Privileged, configuring bundle flow (this sample combines both, for brevity):
    let overrides = overrides(&config_id);
    info!("\nApplying the following overrides:\n{:#?}", &overrides);

    update_config(&update_client, &overrides).await;

    let config = get_config(&registration_client, &config_id).await;
    info!("\nModified configuration:\n{config:#?}");

    info!("\nRolling back previous changes");
    rollback(&update_client).await;

    let config = get_config(&registration_client, &config_id).await;
    info!("Config after rollback:\n{config:#?}");

    Ok(())
}

fn get_rear_view_camera_factory_config() -> RearViewCamera {
    RearViewCamera {
        model: String::from("model 1"),
        horizontal_resolution: 720,
        vertical_resolution: 720,
        x_axis_field_of_view: 70.0,
        y_axis_field_of_view: 70.0,
        is_rgb: false,
        ..Default::default()
    }
}

fn get_config_id(fqin: &ServiceFqin) -> ConfigId {
    ConfigId {
        config_name: "config".to_string(),
        service_fqin: MessageField::some(ProtoFqin {
            vm_name: fqin.get_sdv_vm_name().to_string(),
            package_name: fqin.get_sdv_package_name().to_string(),
            service_name: fqin.get_service_bundle_name().to_string(),
            instance_name: fqin.get_service_instance_name().to_string(),
            ..Default::default()
        }),
        ..Default::default()
    }
}

async fn register_config(
    client: &RegistrationClient,
    config_id: &ConfigId,
    config: &RearViewCamera,
) {
    let config_fd = FileDescriptorSet {
        file: vec![RearViewCamera::descriptor().file_descriptor_proto().clone()],
        ..Default::default()
    };
    let config = Any::pack(config).expect("Failed to pack config");
    let config_metadata = ConfigMetadata {
        descriptor_set: MessageField::some(config_fd),
        default_config: MessageField::some(config.clone()),
        ..Default::default()
    };

    client
        .RegisterConfigMetadata(&RegisterConfigMetadataRequest {
            config_id: MessageField::some(config_id.clone()),
            metadata: MessageField::some(config_metadata),
            config_version: String::from("1.0"),
            ..Default::default()
        })
        .await
        .expect(
            "RegisterConfigMetadata should not fail, even if configuration was registered before",
        );
}

async fn update_config(client: &UpdateClient, overrides: &[ConfigOverride]) {
    let update_id = client
        .StartConfigUpdate(&StartConfigUpdateRequest::new())
        .await
        .expect("StartConfigUpdate() failed")
        .update_id;

    client
        .AddOrUpdateConfigOverride(&AddOrUpdateConfigOverrideRequest {
            update_id,
            configOverride: overrides.to_owned(),
            ..Default::default()
        })
        .await
        .expect("AddOrUpdateConfigOverride() failed");

    client
        .FinishConfigUpdate(&FinishConfigUpdateRequest { update_id, ..Default::default() })
        .await
        .expect("FinishConfigUpdate() failed");
}

fn overrides(config_id: &ConfigId) -> Vec<ConfigOverride> {
    let mut overrides = ConfigOverride {
        config_id: MessageField::some(config_id.to_owned()),
        override_id: "1".to_string(),
        pairs: Vec::new(),
        ..Default::default()
    };

    overrides.pairs.push(ConfigOverrideKeyValue {
        key: String::from("model"),
        value: Option::Some(Value::ValueTxtproto(String::from("\"model 2\""))),
        ..Default::default()
    });

    overrides.pairs.push(ConfigOverrideKeyValue {
        key: String::from("horizontal_resolution"),
        value: Option::Some(Value::ValueTxtproto(String::from("1920"))),
        ..Default::default()
    });

    overrides.pairs.push(ConfigOverrideKeyValue {
        key: String::from("vertical_resolution"),
        value: Option::Some(Value::ValueTxtproto(String::from("1080"))),
        ..Default::default()
    });

    overrides.pairs.push(ConfigOverrideKeyValue {
        key: String::from("x_axis_field_of_view"),
        value: Option::Some(Value::ValueTxtproto(String::from("90.0"))),
        ..Default::default()
    });

    overrides.pairs.push(ConfigOverrideKeyValue {
        key: String::from("y_axis_field_of_view"),
        value: Option::Some(Value::ValueTxtproto(String::from("90.0"))),
        ..Default::default()
    });

    overrides.pairs.push(ConfigOverrideKeyValue {
        key: String::from("is_rgb"),
        value: Option::Some(Value::ValueTxtproto(String::from("true"))),
        ..Default::default()
    });

    vec![overrides]
}

async fn get_config(client: &RegistrationClient, config_id: &ConfigId) -> RearViewCamera {
    let bytes = client
        .GetConfig(&GetConfigRequest {
            config_id: MessageField::some(config_id.clone()),
            ..Default::default()
        })
        .await
        .expect("GetConfig does not fail, as config was registered before")
        .config;
    RearViewCamera::parse_from_bytes(&Any::parse_from_bytes(&bytes).unwrap().value)
        .expect("parse_from_bytes failed")
}

async fn rollback(client: &UpdateClient) {
    client.Rollback(&RollbackRequest::new()).await.expect("Rollback() failed");
}
