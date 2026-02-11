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

//! SDV RPC client for SD sample

use anyhow::{ensure, Context};
use clap::Parser;
use futures::StreamExt;
use rochambeau::{Rochambeau, SINGLE_ACTION_METHOD_ID, STREAMING_ACTIONS_METHOD_ID};
use sdv_comms::id::ServiceFqin;
use sdv_comms::rpc::{Client, ClientOptions};
use sdv_comms::sd::ServiceUnitDefinition;
use sdv_comms::sd::{ServiceDiscoveryManager, UnitNameDiscoveryArgs};
use sdv_comms::ContextRef;
use std::str::FromStr;

static CLIENT_FQIN_STR: &str = "vm-cdc:com.android.sdv.samples.RochambeauJudge/default";
static SERVER_FQIN_STR: &str = "vm-cdc:com.android.sdv.samples.RochambeauPlayer/default";
static UNIT_NAME: &str = "rochambeau-player";

async fn connect_to_server() -> anyhow::Result<Client> {
    let fqin = ServiceFqin::from_str(CLIENT_FQIN_STR).context("Parsing FQIN")?;
    let server_fqin = ServiceFqin::from_str(SERVER_FQIN_STR).context("Parsing FQIN")?;
    let ctx = ContextRef::create(fqin);
    let name_args = UnitNameDiscoveryArgs::new_builder()
        .set_sdv_package_name(ctx.get_self_fqin().get_sdv_package_name())
        .set_service_bundle_name(server_fqin.get_service_bundle_name())
        .set_service_unit_name(UNIT_NAME.to_string())
        .build()
        .context("UnitNameDiscoveryArgs build() failed.")?;
    let discovery_result: Vec<ServiceUnitDefinition> =
        ServiceDiscoveryManager::new(ctx).list_units_by_name(&name_args).collect().await;
    ensure!(!discovery_result.is_empty(), "Rochambeau server not found");
    ensure!(discovery_result.len() == 1, "Multiple Rochambeau servers found");

    let unit_identifier = discovery_result[0].get_unit_identifier();
    let client = Client::create(ctx, unit_identifier, &ClientOptions::default())
        .await
        .context("Connecting to the server")?;
    Ok(client)
}

#[tokio::main]
async fn main() -> anyhow::Result<()> {
    let cli = Cli::parse();
    println!("{}", cli.num_actions);
    let client = connect_to_server().await?;

    if cli.num_actions == 1 {
        let response = client.unary_call(SINGLE_ACTION_METHOD_ID, &[]).await?;
        let action = Rochambeau::try_from(response)?;
        println!("{action}");
    } else {
        let req = [cli.num_actions];
        let mut response = client.server_streaming_call(STREAMING_ACTIONS_METHOD_ID, &req).await?;
        while let Some(Ok(action_bytes)) = response.next().await {
            let action = Rochambeau::try_from(action_bytes)?;
            println!("{action}");
        }
    }
    Ok(())
}

/// Rochambeau Judge (RPC client)
///
/// Discovers and connects to its server, 'rochambeau_player_rs', and requests a single action or a
/// stream of actions.
#[derive(Parser)]
struct Cli {
    /// Number of actions
    #[arg(default_value_t = 1, value_parser = clap::value_parser!(u8).range(1..))]
    num_actions: u8,
}
