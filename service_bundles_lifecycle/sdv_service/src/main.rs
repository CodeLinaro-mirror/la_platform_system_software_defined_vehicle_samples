/*
 * Copyright (C) 2024 The Android Open Source Project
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

//! Command line tool (CLI) for service bundles execution.
//! Allows to manually create, start, stop and destroy service bundles
//! without the Lifecycle Manager AIDL APIs direct access.
//!
//! Note: Requires root access for the correct execution.

// 3rd parties.
use anyhow::Context;
use clap::{Parser, ValueEnum};
use log::{debug, error, info};
use std::str::FromStr;

// SDV libraries.
use sdv_comms_id::ServiceFqin;

// AIDL interfaces.
use google_sdv_identity::aidl::google::sdv::identity::ServiceFqin::ServiceFqin as ServiceFqinAidl;
use google_sdv_lifecycle_manager::aidl::google::sdv::lifecycle::{
    ILifecycleManager::BpLifecycleManager, ILifecycleManager::ILifecycleManager,
};

/// Command line tool to create/start/stop/destroy service bundles by calling
/// Lifecycle Manager API.
///
/// NOTE: This command should be used for debugging purpose and requires root
/// permission on the device for execution.
#[derive(Parser)]
struct CliArgs {
    /// Command to be executed for the given service bundle.
    #[arg(value_enum)]
    command: LifecycleCommand,

    /// FQIN of the service bundle.
    service_bundle_fqin: String,
}

#[derive(Copy, Clone, PartialEq, Eq, PartialOrd, Ord, ValueEnum, Debug)]
enum LifecycleCommand {
    /// DEPRECATED. This command has same behavior as start.
    /// Launches service bundle.
    /// This includes service bundle creation and onStart event call.
    Launch,

    /// Transitions a service bundle to the created (stopped) state.
    /// If service bundle is not created, it will launch the process first and then call onCreate.
    /// If service bundle is already started, it will call onStop.
    /// Does not execute service bundle onStart event.
    Create,

    /// Transitions a service bundle to the started state.
    /// If service bundle is not created, it will launch the process, call onCreate and then onStart.
    /// If service bundle is already created, it will call onStart.
    Start,

    /// DEPRECATED. This command has same behavior as create.
    /// Stops service bundle.
    /// Does not destroy service bundle process.
    Stop,

    /// Transitions a service bundle to the destroyed state.
    /// If service bundle is not created, no work is done.
    /// If service bundle is created, it will call onDestroy.
    /// If service bundle is started, it will call onStop and onDestroy.
    /// Service bundle process is terminated after this call.
    Destroy,

    /// DEPRECATED. This command has same behavior as destroy.
    /// Shutdowns service bundle.
    /// This includes service bundle onStop event call and process destruction.
    Shutdown,
}

fn main() -> anyhow::Result<()> {
    main_impl().inspect_err(|e| {
        error!("SDV service bundle CLI execution failed with an error: {e}");
    })
}

fn main_impl() -> anyhow::Result<()> {
    sdv_log::init_logger("sdv_service_bundle")?;
    let args = CliArgs::parse();
    let fqin_str = &args.service_bundle_fqin;
    debug!("Service bundle '{fqin_str}' to be '{:#?}'.", args.command);
    let fqin = ServiceFqin::from_str(fqin_str)
        .with_context(|| format!("Failed to parse FQIN from string: {fqin_str}"))?;
    let fqin = ServiceFqinAidl::from(fqin);
    let lifecycle_manager = get_lifecycle_manager();

    match args.command {
        LifecycleCommand::Launch | LifecycleCommand::Start => {
            lifecycle_manager
                .startService(&fqin)
                .with_context(|| "Failed to start service bundle")?;
        }
        LifecycleCommand::Create | LifecycleCommand::Stop => {
            lifecycle_manager
                .launchService(&fqin)
                .with_context(|| "Service bundle process failed to create")?;
            info!("Service bundle successfully created");
        }
        LifecycleCommand::Destroy | LifecycleCommand::Shutdown => {
            lifecycle_manager
                .shutdownService(&fqin)
                .with_context(|| "Failed to destroy service bundle")?;
        }
    };

    info!("Service bundle '{fqin_str}' succeed to finished command '{:#?}'.", args.command);
    Ok(())
}

/// Gets lifecycle manager binder service handler.
fn get_lifecycle_manager() -> binder::Strong<dyn ILifecycleManager> {
    let descriptor =
        <BpLifecycleManager as ILifecycleManager>::get_descriptor().to_owned() + "/default";
    binder::wait_for_interface(&descriptor)
        .with_context(|| {
            format!(
                "Unable to find {descriptor}. Please make sure that you run under root (adb root)."
            )
        })
        .unwrap()
}
