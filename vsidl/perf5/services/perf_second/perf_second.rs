/*
 * Copyright (C) 2026 The Android Open Source Project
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

//! Shared library implementing 'PerfSecond' service bundle logic.

use futures::StreamExt;
use log::{debug, error, info, warn};
use sample::service_bundle_configuration::get_property;
use sdv::mw::{clientlib, Communicate, SdvComms, SubscribeOptions};
use sdv::status::SdvResult;
use sdv_mw_rs_com_android_sdv_sample_perf5_perf_second::{publisher, subscriber};
use sdv_proto_test_messages::repeated_nested_test_message::RepeatedNestedTestMessage;
use sdv_proto_test_messages::small_test_message::SmallTestMessage;
use std::sync::Arc;
use tokio_util::sync::CancellationToken;

sdv::lifecycle::register_service_bundle!(PerfSecondServiceBundle);

// Disable publisher
const SYS_PROP_DISABLE_PUB_SECOND: &str =
    "persist.com.android.sdv.sample.perf5.perf_second.disable_pub";
// Disable subscriber
// This also disables publishing messages, because messages are only
// published when a message is received
const SYS_PROP_DISABLE_SUB_SECOND: &str =
    "persist.com.android.sdv.sample.perf5.perf_second.disable_sub";
// Switch to SmallTestMessage pub/sub
const SYS_PROP_SMALL_MESSAGE: &str = "persist.com.android.sdv.sample.perf5.small_test_message";

struct PerfSecondServiceBundle {
    // Used to shutdown a runtime after on_stop request
    cancellation_token: Option<CancellationToken>,
    // Entry point for comm stack APIs
    context: sdv::comms::ContextRef,
}

impl ServiceBundle for PerfSecondServiceBundle {
    // Called once with the process creation
    fn new(context: sdv::comms::ContextRef) -> PerfSecondServiceBundle {
        if let Err(err) = sdv::tracing::try_init_tracing() {
            warn!("Failed to init service bundles tracing: {err}");
        }
        PerfSecondServiceBundle { cancellation_token: None, context }
    }

    // Called on request to start a service bundle
    fn on_start(&mut self) {
        debug!("on_start called for service bundle...");
        let context = self.context;
        // Create a cancellation token and pass it down the thread to a runtime
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        let Ok(runtime) = tokio::runtime::Builder::new_current_thread().enable_time().build()
        else {
            panic!("Failed to start the runtime!");
        };
        // Since we must not block the current thread - we spawn our own and detach it
        debug!("spawning thread for service bundle...");
        let _ = std::thread::spawn(move || {
            // Due to async nature of MW/Comms APIs we have to execute a service bundle inside
            // a runtime (Tokio)
            runtime.block_on(async move {
                // Call `sdv_main` which contains a business logic. The function is not supposed to
                // return. The execution must be halted only by on_stop request coming from the
                // lifecycle manager.
                debug!("Calling sdv_main...");
                let res = tokio::select! {
                    res = sdv_main(Arc::new(SdvComms{context})) => res,
                    () = cancellation_token.cancelled() => Err(sdv::status::SdvStatus::new(sdv::status::SdvStatusCode::Cancelled)),
                };
                error!("Service bundle loop stopped: {res:?}.");
            });
            // Manually drop the runtime for transparency reason. It will immediately stop all the
            // execution of a business logic and gracefully free all the allocated resources.
            // Discovering of service units offered by this service bundle are no longer possible.
            // NOTE: It will NOT stop any thread created by users themselves. For example by
            // calling `tokio::spawn_blocking` or `std::thread::spawn`. Developers should handle
            // such cases on their own.
            drop(runtime);
        });
    }

    // Called on request to stop a service bundle
    fn on_stop(&mut self) {
        // Trigger cancellation token to exit Tokio runtime execution and drop it
        self.cancellation_token.as_mut().expect("Must have been created on_start").cancel();
        self.cancellation_token = None;
    }
}

// 'sdv_main' is supposed to serve as an entry point for all the business logic of a service.
// The code above might be replace by a single macro which should be used to annotated this
// function.
async fn sdv_main(comms: Arc<dyn Communicate>) -> sdv::status::SdvResult<()> {
    let use_small_test_message = get_property::<bool>(SYS_PROP_SMALL_MESSAGE, false);
    let mut subscriber_futures_join_set = tokio::task::JoinSet::new();

    if use_small_test_message {
        let pub_channel = publisher::Channel::<SmallTestMessage>::SMALL_TWO;
        let sub_channel = subscriber::Channel::<SmallTestMessage>::SMALL_ONE;
        setup_pub_sub(pub_channel, sub_channel, comms.as_ref(), &mut subscriber_futures_join_set)
            .await?;
    } else {
        let pub_channel = publisher::Channel::<RepeatedNestedTestMessage>::REPEATED_TWO;
        let sub_channel = subscriber::Channel::<RepeatedNestedTestMessage>::REPEATED_ONE;
        setup_pub_sub(pub_channel, sub_channel, comms.as_ref(), &mut subscriber_futures_join_set)
            .await?;
    }

    while let Some(e) = subscriber_futures_join_set.join_next().await {
        // One of the futures has completed which indicates an abnormal behavior.
        // Initiating a resubscription could be performed at such a case.
        debug!("{e:?}");
    }
    Ok(())
}

async fn setup_pub_sub<PubChannel, SubChannel>(
    pub_channel: &PubChannel,
    sub_channel: &SubChannel,
    comms: &dyn Communicate,
    subscriber_futures_join_set: &mut tokio::task::JoinSet<()>,
) -> SdvResult<()>
where
    PubChannel: clientlib::publisher::Channel,
    SubChannel: clientlib::subscriber::Channel,
    // message type of publisher and subscriber must be the same:
    PubChannel: clientlib::publisher::Identity<
        ProtoMessage = <SubChannel as clientlib::subscriber::Identity>::ProtoMessage,
    >,
{
    let disable_pub = get_property::<bool>(SYS_PROP_DISABLE_PUB_SECOND, false);
    let disable_sub = get_property::<bool>(SYS_PROP_DISABLE_SUB_SECOND, false);

    let publisher = if !disable_pub {
        Some(clientlib::create_publisher(comms, pub_channel).await.unwrap())
    } else {
        None
    };

    if !disable_sub {
        debug!("Waiting for publisher for variant '{sub_channel:?}'...");
        sample_perf5_utils::wait_for_publisher_to_be_available(comms, sub_channel).await;
        let observer =
            clientlib::create_observer(comms, sub_channel, &SubscribeOptions::default()).await?;
        debug!("Created observer for subscriber for variant '{sub_channel:?}'");
        subscriber_futures_join_set.spawn(read_test_message(observer, publisher));
        debug!("Created future for subscriber for variant '{sub_channel:?}'");
    }

    Ok(())
}

async fn read_test_message<M: protobuf::Message>(
    mut subscription: std::pin::Pin<
        Box<dyn futures::stream::Stream<Item = sdv::status::SdvResult<Vec<M>>> + Send>,
    >,
    publisher: Option<sdv::mw::Publisher<M>>,
) {
    // Reading incoming messages and logging them
    while let Some(Ok(message)) = subscription.next().await {
        debug!("Read message.");

        info!("Sending back received message...");
        // Go though publications and publish a message each second
        if let Some(publisher) = &publisher {
            match publisher.publish_batch(&message) {
                Ok(_) => info!("Publisher has sent message"),
                Err(e) => warn!("Error while sending the TestMessage: {e:?}"),
            };
        }
    }
}
