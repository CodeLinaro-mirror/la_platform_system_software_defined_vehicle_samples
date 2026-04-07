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

//! Shared library implementing 'MultipubBundleStable' service bundle logic.

#![allow(unused_imports)]

use futures::Stream;
use futures_util::stream::StreamExt;
use log::{debug, error, info, warn};
use sdv::mw::RpcClient;
use sdv::mw::SdvComms;
use sdv::mw::{Availability, SubscribeOptions};
use sdv::status::SdvResult;
use std::fmt::Debug;
use std::pin::Pin;
use std::sync::Arc;
use std::time::Duration;
use tokio::time::sleep;
use tokio_util::sync::CancellationToken;

use vsidl_compatibility_test_stable_proto::signals::CabinTemp;

sdv::lifecycle::register_service_bundle!(MultipubBundleStableServiceBundle);

struct MultipubBundleStableServiceBundle {
    cancellation_token: Option<CancellationToken>,
    context: ContextRef,
}

impl ServiceBundle for MultipubBundleStableServiceBundle {
    fn new(context: ContextRef) -> Self {
        if let Err(err) = sdv::tracing::try_init_tracing() {
            warn!("Failed to init service bundles tracing: {err}");
        }
        Self { cancellation_token: None, context }
    }

    fn on_start(&mut self) {
        debug!("on_start called for service bundle...");
        let context = self.context;
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        let Ok(runtime) =
            tokio::runtime::Builder::new_current_thread().enable_time().enable_io().build()
        else {
            panic!("Failed to start the runtime!");
        };
        debug!("spawning thread for service bundle...");
        let _ = std::thread::spawn(move || {
            runtime.block_on(async move {
                debug!("Creating service bundle...");
                let service_bundle =
                    match sdv_mw_rs_com_android_sdv_sample_compatibility_stable_multipub_bundle_stable::MultipubBundleStable::new(
                        Arc::new(SdvComms{context}),
                    ).await {
                        Ok(service) => service,
                        Err(e) => panic!("{e}"),
                    };
                debug!("Calling sdv_main...");
                let res = tokio::select! {
                    res = sdv_main(service_bundle) => res,
                    () = cancellation_token.cancelled() => Err(sdv::status::SdvStatus::new(sdv::status::SdvStatusCode::Cancelled)),
                };
                error!("Service bundle loop stopped: {res:?}.");
            });
            drop(runtime);
        });
    }

    fn on_stop(&mut self) {
        self.cancellation_token.as_mut().expect("Must have been created on_start").cancel();
        self.cancellation_token = None;
    }
}

async fn sdv_main(
    mut service_bundle: sdv_mw_rs_com_android_sdv_sample_compatibility_stable_multipub_bundle_stable::MultipubBundleStable,
) -> sdv::status::SdvResult<()> {
    info!("Starting service bundle 'MultipubBundleStable'");

    let mut futures_join_set = tokio::task::JoinSet::new();

    let publisher = service_bundle
        .take_publisher(
            sdv_mw_rs_com_android_sdv_sample_compatibility_stable_multipub_bundle_stable::publisher::Channel::<
                CabinTemp,
            >::UNIQUE,
        )
        .expect("Failed to take publisher CabinTemp#UNIQUE");
    futures_join_set.spawn(handle_cabin_temp_unique_publisher(publisher));

    while let Some(e) = futures_join_set.join_next().await {
        error!("Future joined with result: {e:?}");
    }

    Ok(())
}

async fn handle_cabin_temp_unique_publisher(publisher: sdv::mw::Publisher<CabinTemp>) {
    loop {
        sleep(Duration::from_secs(1)).await;
        let message = CabinTemp {
            publishing_bundle: "MultipubBundleStable".to_string(),
            ..Default::default()
        };
        info!("Publishing on CabinTemp#UNIQUE");
        publisher.publish(&message).unwrap();
    }
}
