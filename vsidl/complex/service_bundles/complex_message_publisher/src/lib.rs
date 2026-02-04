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
//! ComplexMessagePublisher service bundle.

use log::{debug, info, trace, warn};
use protobuf::MessageField;
use std::sync::Arc;
use std::thread::JoinHandle;
use tokio::time;
use tokio_util::sync::CancellationToken;
use tracing::instrument;

// SDV libraries.
use sdv::comms::id::ServiceFqin;
use sdv::mw::SdvComms;
use sdv::status::{SdvStatus, SdvStatusCode};

// Generated code and libraries.
use complex_message_sample_catalog_proto::complex_message::complex_message::InnerMessage;
use complex_message_sample_catalog_proto::complex_message::{ComplexMessage, MyEnum, MyMessage};
use complex_message_sample_catalog_proto::complex_message_rpc::{
    GetComplexMessageRequest, GetComplexMessageResponse,
};
use sdv_mw_rs_com_android_sdv_sample_complex_complex_message_publisher::publisher::Variant as MWComplexMessagePublisherVariant;
use sdv_mw_rs_com_android_sdv_sample_complex_complex_message_publisher::ComplexMessagePublisher as MwComplexMessagePublisher;

/// ComplexMessagePublisher service bundle.
pub struct ComplexMessagePublisher {
    // Entry point for comm stack APIs.
    context: ContextRef,
    // Used to shutdown a runtime after on_stop request
    cancellation_token: Option<CancellationToken>,
    // Execution thread to get results when the bundle is stopped.
    execution_thread: Option<JoinHandle<()>>,
}

// Register the new service bundle.
sdv::lifecycle::register_service_bundle!(ComplexMessagePublisher);

impl ServiceBundle for ComplexMessagePublisher {
    /// Creates a new instance of the ComplexMessagePublisher.
    /// Called when service bundle is created by the system.
    ///
    /// Context object is provided as a parameter that gives access to the
    /// communication stack APIs.
    #[instrument(skip(context), fields(fqin = %context.get_self_fqin()))]
    fn new(context: ContextRef) -> ComplexMessagePublisher {
        // Init tracing.
        if let Err(err) = sdv_tracing::try_init_tracing() {
            warn!("Failed to init service bundles tracing: {err}");
        }
        // Memory allocations and static data loading should be done as
        // part of this method.
        //
        // Loading of the dynamic resources (sockets, files, etc)
        // is strongly discouraged due to possible Suspend-to-RAM scenario.
        //
        // The dynamic data can be loaded in the [Self::on_start()] method.
        debug!("Creating {}.", context.get_self_fqin());
        ComplexMessagePublisher { context, cancellation_token: None, execution_thread: None }
    }

    /// Called when the service bundle is started by the system.
    #[instrument(skip(self), fields(fqin = %self.context.get_self_fqin()))]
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
    #[instrument(skip(self), fields(fqin = %self.context.get_self_fqin()))]
    fn on_stop(&mut self) {
        // Stop phase requires the service bundle to delete the dynamic resources
        // (sockets, files, etc) that were previously allocated in the [Self::on_start()] method.
        debug!("Stopping {}.", self.context.get_self_fqin());
        // Trigger cancellation token to exit Tokio runtime execution and drop it.
        if let Some(cancellation_token) = self.cancellation_token.as_mut() {
            cancellation_token.cancel();
            self.cancellation_token = None;
        } else {
            warn!("Cancellation token must have been created on_start.");
        }
        trace!("Joining execution thread {:#?}.", self.execution_thread);
        // TODO (b/392541025): Add waiting timeout to avoid JoinHandle::join be blocked.
        let result = self.execution_thread.take().map(JoinHandle::join);
        trace!("Joined execution thread with {result:?}.");
    }
}

/// Called when the service bundle is destroyed by the system.
impl Drop for ComplexMessagePublisher {
    #[instrument(skip(self), fields(fqin = %self.context.get_self_fqin()))]
    fn drop(&mut self) {
        // Static resources deallocation needs to be implemented in the drop method.
        debug!("Drop {}.", self.context.get_self_fqin());
    }
}

impl ComplexMessagePublisher {
    fn create_cancellation_token(&mut self) -> CancellationToken {
        let cancellation_token = CancellationToken::new();
        self.cancellation_token = Some(cancellation_token.clone());
        cancellation_token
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

#[instrument(skip_all)]
fn spawn_execution_thread(
    cancellation_token: CancellationToken,
    context: ContextRef,
) -> JoinHandle<()> {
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
            let mw_complex_message_publisher =
                match MwComplexMessagePublisher::new(
                    Arc::new(SdvComms{context}),
                    (Arc::new(ComplexMessageRPCImpl::new()), )).await {
                    Ok(service) => service,
                    Err(e) => panic!("Unable to create Middleware ComplexMessagePublisher: {e}"),
                };
            // Call `complex_message_publisher_main` which contains a business logic.
            // The function is not supposed to return.
            // The execution must be halted only by `on_stop` request coming from the
            // lifecycle manager.
            let res = tokio::select! {
                res = complex_message_publisher_main(mw_complex_message_publisher) => res,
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

// 'complex_message_publisher_main' is supposed to serve as an entry point for all the business logic of a service.
#[instrument(skip_all)]
async fn complex_message_publisher_main(
    mut mw_complex_message_publisher: MwComplexMessagePublisher,
) -> sdv::status::SdvResult<()> {
    let mut futures_join_set = tokio::task::JoinSet::new();
    // -- Publication of ComplexMessages --
    // Take ownership of publications from service bundle and put them in an array.
    let publishers: Vec<sdv::mw::Publisher<ComplexMessage>> =
        MWComplexMessagePublisherVariant::<ComplexMessage>::ALL_VARIANTS
            .iter()
            .map(|v| mw_complex_message_publisher.take_publisher(*v).expect("Must not be taken"))
            .collect();
    futures_join_set.spawn(publish_messages(publishers));

    let mut main_result = Ok(());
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

// Start publishing messages.
#[instrument(skip_all)]
async fn publish_messages(publishers: Vec<sdv::mw::Publisher<ComplexMessage>>) {
    let mut interval = get_communication_interval();
    let message = ComplexMessage {
        value: 42,
        my_message: new_my_message(123, 456.789),
        inner_messages: vec![
            InnerMessage {
                nested_my_message: new_my_message(10, 999.999),
                str: "Testing".to_string(),
                ..Default::default()
            },
            InnerMessage {
                nested_my_message: new_my_message(456, 0.0001),
                str: "This is the second message".to_string(),
                ..Default::default()
            },
        ],
        my_enum: MyEnum::MY_ENUM_FIRST.into(),
        ..Default::default()
    };

    debug!("Set up to send every {:?} {:#?}.", interval.period(), message);

    loop {
        interval.tick().await;
        for publisher in &publishers {
            match publisher.publish(&message) {
                Ok(_) => info!("Sent {message:#?}"),
                Err(e) => warn!("Error to sent the ComplexMessage: {e:?}"),
            };
        }
    }
}

/// `ComplexMessageRPC` implementation.
struct ComplexMessageRPCImpl {}

impl ComplexMessageRPCImpl {
    fn new() -> Self {
        Self {}
    }
}

#[async_trait::async_trait]
impl com_android_sdv_sample_complex_complex_message_rpc_rpc::Interface for ComplexMessageRPCImpl {
    async fn GetComplexMessage(
        &self,
        _caller_id: ServiceFqin,
        request: &GetComplexMessageRequest,
    ) -> sdv::status::SdvResult<GetComplexMessageResponse> {
        info!("Received RPC Request: {:#?}", request);
        let mut message = request.message.clone().unwrap_or_default();
        message.value += 1;

        let response = GetComplexMessageResponse {
            message: MessageField::some(message),
            ..Default::default()
        };
        info!("Sending RPC Response: {:#?}", response);

        Ok(response)
    }
}
