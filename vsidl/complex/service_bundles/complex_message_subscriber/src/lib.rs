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
//! ComplexMessageSubscriber service bundle.

use futures::stream::Stream;
use futures::StreamExt;
use log::{debug, error, info, trace, warn};
use protobuf::MessageField;
use std::pin::Pin;
use std::sync::Arc;
use std::thread::JoinHandle;
use std::time::Duration;
use tokio::time;
use tokio_util::sync::CancellationToken;

// SDV libraries.
use sdv::mw::{ClientOptions, RpcClient, SdvComms, SubscribeOptions, UnitName};
use sdv::status::{SdvResult, SdvStatus, SdvStatusCode};

// Generated code and libraries.
use com_android_sdv_sample_complex_complex_message_rpc_rpc::Client as ComplexMessageRpcClient;
use complex_message_sample_catalog_proto::complex_message::complex_message::InnerMessage;
use complex_message_sample_catalog_proto::complex_message::{ComplexMessage, MyEnum, MyMessage};
use complex_message_sample_catalog_proto::complex_message_rpc::GetComplexMessageRequest;
use sdv_mw_rs_com_android_sdv_sample_complex_complex_message_subscriber::subscriber::Variant as MwComplexMessageSubscriberVariant;
use sdv_mw_rs_com_android_sdv_sample_complex_complex_message_subscriber::ComplexMessageSubscriber as MWComplexMessageSubscriber;

/// ComplexMessageSubscriber service bundle.
pub struct ComplexMessageSubscriber {
    // Entry point for comm stack APIs.
    context: ContextRef,
    // Used to shutdown a runtime after on_stop request
    cancellation_token: Option<CancellationToken>,
    // Execution thread to get results when the bundle is stopped.
    execution_thread: Option<JoinHandle<()>>,
}

// Register the new service bundle.
sdv::lifecycle::register_service_bundle!(ComplexMessageSubscriber);

impl ServiceBundle for ComplexMessageSubscriber {
    /// Creates a new instance of the ComplexMessageSubscriber.
    /// Called when service bundle is created by the system.
    ///
    /// Context object is provided as a parameter that gives access to the
    /// communication stack APIs.
    fn new(context: ContextRef) -> ComplexMessageSubscriber {
        // Memory allocations and static data loading should be done as
        // part of this method.
        //
        // Loading of the dynamic resources (sockets, files, etc)
        // is strongly discouraged due to possible Suspend-to-RAM scenario.
        //
        // The dynamic data can be loaded in the [Self::on_start()] method.
        debug!("Creating {}.", context.get_self_fqin());
        ComplexMessageSubscriber { context, cancellation_token: None, execution_thread: None }
    }

    /// Called when the service bundle is started by the system.
    fn on_start(&mut self) {
        // Dynamic resources(sockets, files, etc) should be allocated during this call.
        debug!("Starting {}.", self.context.get_self_fqin());

        // Spawn new execution thread to avoid blocking the `on_start` method.
        // New thread creates tokio runtime and starts MW and Comm Stack.
        let new_thread = spawn_execution_thread(self.create_cancellation_token(), self.context);
        self.execution_thread = Some(new_thread);
    }

    /// Called when the service bundle is stopped by the system in preparation
    /// for shutdown or suspend to RAM/Disc.
    fn on_stop(&mut self) {
        // Stop phase requires the service bundle to delete the dynamic resources
        // (sockets, files, etc) that were previously allocated in the [Self::on_start()] method.
        debug!("Stopping {}.", self.context.get_self_fqin());
        // Trigger cancellation token to exit Tokio runtime execution and drop it
        if let Some(cancellation_token) = self.cancellation_token.as_mut() {
            cancellation_token.cancel();
            self.cancellation_token = None;
        } else {
            warn!("Cancellation token must have been created on_start");
        }
        trace!("Joining execution thread {:#?}.", self.execution_thread);
        // TODO (b/392541025): Add waiting timeout to avoid JoinHandle::join be blocked.
        let result = self.execution_thread.take().map(JoinHandle::join);
        trace!("Joined execution thread with {result:?}.");
    }
}

/// Called when the service bundle is destroyed by the system.
impl Drop for ComplexMessageSubscriber {
    fn drop(&mut self) {
        // Static resources deallocation needs to be implemented in the drop method.
        debug!("Drop {}.", self.context.get_self_fqin());
    }
}

impl ComplexMessageSubscriber {
    fn create_cancellation_token(&mut self) -> CancellationToken {
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        cancellation_token
    }
}

fn spawn_execution_thread(
    cancellation_token: CancellationToken,
    context: ContextRef,
) -> std::thread::JoinHandle<()> {
    let Ok(runtime) =
        tokio::runtime::Builder::new_current_thread().enable_time().enable_io().build()
    else {
        panic!("Failed to start the tokio runtime!");
    };
    std::thread::spawn(move || {
        // Due to async nature of MW/Comms APIs we have
        // to execute a service bundle inside a runtime (Tokio).
        runtime.block_on(async move {
            debug!("Starting {} execution loop", context.get_self_fqin());
            // Create a middleware generated service bundle object.
            let mw_complex_message_subscriber =
                match MWComplexMessageSubscriber::new(Arc::new(SdvComms{context})).await {
                    Ok(service) => service,
                    Err(e) => panic!("Unable to create Middleware ComplexMessageSubscriber: {e}"),
                };
            // Call `complex_message_subscriber_main` which contains a business logic.
            // The function is not supposed to return.
            // The execution must be halted only by `on_stop` request coming from the
            // lifecycle manager.
            let res = tokio::select! {
                res = complex_message_subscriber_main(mw_complex_message_subscriber) => res,
                () = cancellation_token.cancelled() => Err(SdvStatus::new(SdvStatusCode::Cancelled)),
            };
            debug!("Stopped {} execution loop with result: {res:?}.", context.get_self_fqin());
        });
        // Dropping tokio runtime immediately stops all the execution of a business logic
        // and gracefully free all the allocated resources.
        // Discovering of service units offered by this service bundle are no longer possible.
        //
        // This does not stop a thread created with `tokio::spawn_blocking` or `std::thread::spawn`.
        // The created execution thread will be joined in `onStop` method.
        drop(runtime);
    })
}

// 'complex_message_subscriber_main' is supposed to serve as an entry point for all the business logic of a service.
async fn complex_message_subscriber_main(
    mut mw_complex_message_subscriber: MWComplexMessageSubscriber,
) -> SdvResult<()> {
    let mut futures_join_set = tokio::task::JoinSet::new();

    // -- Pub/Sub --
    // Subscription for all ComplexMessage variant.
    let variants = MwComplexMessageSubscriberVariant::<ComplexMessage>::ALL_VARIANTS;
    // Create a vector of futures for every variant of a message.
    for variant in variants {
        wait_for_publisher_to_be_available(&mut mw_complex_message_subscriber, variant).await;
        time::sleep(Duration::from_secs(15)).await;
        let sub = mw_complex_message_subscriber
            .create_observer(variant, &SubscribeOptions::default())
            .await?;
        // Monitor any subscription event.
        futures_join_set.spawn(monitor_topic(sub));
    }
    debug!("Publications observer started");

    // -- RPC --
    // Find RPC service. Retries for max 30 secs if server cannot be found immediately.
    let complex_message_rpc_client =
        wait_for_rpc_to_be_available(&mw_complex_message_subscriber).await?;
    futures_join_set.spawn(monitor_rpc(complex_message_rpc_client));
    debug!("RPC calling started");

    let mut main_result = Ok(());
    // Monitor all spawned future for errors.
    while let Some(result) = futures_join_set.join_next().await {
        // One of the futures has completed which indicates an abnormal behavior.
        // Initiating a resubscription could be performed at such a case.
        warn!("{result:?}");
        // Save the 1st detected error as SdvStatus.
        main_result = main_result.and(
            result.map_err(|join_error| SdvStatus::with_cause(SdvStatusCode::Unknown, join_error)),
        );
    }
    main_result
}

// Waits for the `variant` to become available on this or cross-VM.
async fn wait_for_publisher_to_be_available(
    mw_service_bundle: &mut MWComplexMessageSubscriber,
    variant: &MwComplexMessageSubscriberVariant<ComplexMessage>,
) {
    let mut registration_event_stream = mw_service_bundle
        .create_registration_event_stream(variant, &SubscribeOptions::default())
        .await
        .expect("unable to generate a registration event");
    debug!("Waiting for publisher {variant:#?}");
    loop {
        match registration_event_stream.next().await {
            Some(sdv::mw::Availability::Available) => break, // Subscription topic registered.
            Some(sdv::mw::Availability::Unavailable) => {}   // Topic unregistered (ignore for now).
            None => {}                                       // Stream termination (ignore for now).
        }
    }
    debug!("Publisher found");
}

// Waits for the RPC client to become available on this or cross-VM.
async fn wait_for_rpc_to_be_available(
    mw_service_bundle: &MWComplexMessageSubscriber,
) -> SdvResult<ComplexMessageRpcClient> {
    let sleep_duration = Duration::from_secs(1);
    let mut retries = 30;
    loop {
        let result = mw_service_bundle
            .create_rpc_client::<ComplexMessageRpcClient>(
                UnitName::builder()
                    .vm_name("")
                    .package_name("com.android.sdv.sample.complex")
                    .bundle_name("ComplexMessagePublisher")
                    .service_unit_name(ComplexMessageRpcClient::DEFAULT_UNIT_NAME)
                    .build()
                    .unwrap(),
                ClientOptions::default(),
            )
            .await;
        if result.is_ok() {
            return result;
        }
        retries -= 1;
        if retries < 0 {
            return result;
        }
        // Retry after sleep
        time::sleep(sleep_duration).await;
    }
}

fn get_communication_interval() -> time::Interval {
    const DEFAULT_MS: u64 = 3_000;
    let mut interval = time::interval(time::Duration::from_millis(DEFAULT_MS));
    interval.set_missed_tick_behavior(time::MissedTickBehavior::Skip);
    interval
}

fn new_my_message(a: u32, b: f64) -> MessageField<MyMessage> {
    MessageField::some(MyMessage { a, b, ..Default::default() })
}

async fn monitor_rpc(complex_message_rpc_client: ComplexMessageRpcClient) {
    let mut interval = get_communication_interval();
    let request = GetComplexMessageRequest {
        message: MessageField::some(ComplexMessage {
            value: 987,
            my_message: new_my_message(888, 1.23),
            inner_messages: vec![
                InnerMessage {
                    nested_my_message: new_my_message(1000, 7.654),
                    str: "The first one".to_string(),
                    ..Default::default()
                },
                InnerMessage {
                    nested_my_message: new_my_message(234, std::f64::consts::PI),
                    str: "And another".to_string(),
                    ..Default::default()
                },
            ],
            my_enum: MyEnum::MY_ENUM_FIRST.into(),
            ..Default::default()
        }),
        ..Default::default()
    };
    debug!("Set up to call `GetComplexMessage` every {:?} with {:#?}.", interval.period(), request);
    loop {
        interval.tick().await;
        match complex_message_rpc_client.GetComplexMessage(&request).await {
            Ok(response) => {
                info!("RPC Request: {request:#?}");
                info!("RPC Response: {response:#?}");
            }
            Err(e) => error!("ComplexMessageRPC error for {request}: {e}"),
        };
    }
}

async fn monitor_topic(
    mut subscription: Pin<Box<dyn Stream<Item = SdvResult<Vec<ComplexMessage>>> + Send>>,
) {
    // Reading incoming messages and logging them.
    while let Some(Ok(messages)) = subscription.next().await {
        info!("Subscribed message received: {:#?}", messages.as_slice());
    }
}
