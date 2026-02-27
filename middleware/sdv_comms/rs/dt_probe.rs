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
//! DataTunnel Instant Read application
use clap::Parser;
use futures::StreamExt;
use sdv_comms::dt::InstantReader;
use sdv_comms::id::ServiceFqin;
use sdv_comms::sd::{ServiceDiscoveryManager, UnitNameDiscoveryArgs};
use sdv_comms::ContextRef;
use std::str::FromStr;
use std::thread;
use std::time::Duration;

static SERVICE_FQIN_STR: &str = "vm-name:com.google.comms_stack_tests.SDE2Etests";

const DEF_PACKAGE_NAME: &str = "com.android.sdv.dt";
const DEF_SERVICE_NAME: &str = "CommsClientApp";

/// DataTunnel Instant Read app
#[derive(Parser, Debug)]
#[command(version = "0.1", about = "DataTunnel Instant Read app", long_about = None)]
struct Args {
    /// Package Name
    #[arg(short, long, default_value_t = DEF_PACKAGE_NAME.to_string())]
    package_name: String,

    /// Service Name
    #[arg(short, long, default_value_t = DEF_SERVICE_NAME.to_string())]
    service_name: String,

    /// Number of messages to fetch
    #[arg(short, long, default_value_t = 1)]
    count: u8,

    /// Interval between probs in milliseconds
    #[arg(short, long, default_value_t = 500)]
    interval: u16,
}

#[tokio::main]
async fn main() {
    let args = Args::parse();

    let fqin_str = SERVICE_FQIN_STR.to_string() + "ByName/discover-publisher-by-name";
    let fqin = ServiceFqin::from_str(&fqin_str).expect("ServiceFqin should not be malformed");
    let ctx = ContextRef::create(fqin.clone());

    let name_args = UnitNameDiscoveryArgs::new_builder()
        .set_sdv_package_name(&args.package_name)
        .set_service_bundle_name(&args.service_name)
        .build()
        .expect("UnitNameDiscoveryArgs build() failed");
    let suds =
        ServiceDiscoveryManager::new(ctx).list_units_by_name(&name_args).collect::<Vec<_>>().await;

    if !suds.is_empty() {
        let unit_id = suds[0].get_unit_identifier();
        println!(
            "Fetching last message from {}:{}:{}",
            &args.package_name,
            &args.service_name,
            unit_id.get_unit_name()
        );
        for _ in 0..args.count {
            // Fetch the last message and check its size
            let received_message = InstantReader::get_last_message(ctx, &unit_id)
                .await
                .expect("Failed to read the last message");
            println!(
                "Received {} bytes: [{:02X},{:02X} .. {:02X},{:02X}]",
                received_message.len(),
                received_message[0],
                received_message[1],
                received_message[received_message.len() - 2],
                received_message[received_message.len() - 1]
            );
            thread::sleep(Duration::from_millis(args.interval as u64));
        }
    } else {
        println!("Unable to find any publication!");
    }
}
