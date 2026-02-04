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

use log::debug;
use sdv_comms::ContextRef;
use sdv_lifecycle_client::service_bundle::ServiceBundle;
use sdv_mw_rs_comms::codec::{decode, encode};
use sdv_proto_test_messages::repeated_nested_test_message::RepeatedNestedTestMessage;
use std::fmt;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Arc;
use std::thread;
use std::time::Instant;

pub struct PerformanceServiceBundle {
    context: ContextRef,
    running: Arc<AtomicBool>,
}

impl ServiceBundle for PerformanceServiceBundle {
    fn new(context: ContextRef) -> PerformanceServiceBundle {
        sdv_tracing::init_tracing();
        PerformanceServiceBundle { context, running: Arc::new(AtomicBool::new(false)) }
    }

    fn on_start(&mut self) {
        debug!("Starting {}.", self.context.get_self_fqin());

        self.running.store(true, Ordering::Relaxed);
        spawn_execution_thread(self.running.clone(), self.context);
    }

    fn on_stop(&mut self) {
        debug!("Stopping {}.", self.context.get_self_fqin());
        self.running.store(false, Ordering::Relaxed)
    }
}

impl Drop for PerformanceServiceBundle {
    fn drop(&mut self) {
        debug!("drop() called");
    }
}

#[derive(Default, Debug)]
struct SerializationMetadata {
    description: String,
    payload_size: u128,
    byte_size: u128,
    message_creation_time_ns: u128,
    encoding_time_ns: u128,
    decoding_time_ns: u128,
}

impl fmt::Display for SerializationMetadata {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        write!(
            f,
            "'{}.\nVector Size: {}, Byte Size: {}, Creation Time: {}, Encoding Time: {} ns, Decoding Time: {} ns",
            self.description,
            self.payload_size,
            self.byte_size,
            self.message_creation_time_ns,
            self.encoding_time_ns,
            self.decoding_time_ns
        )
    }
}

#[tracing::instrument(skip(proto))]
fn measure_encode_decode<T: protobuf::Message + std::fmt::Debug>(
    proto: &T,
    metadata: &mut SerializationMetadata,
) {
    let mut total_time_encode_ns = 0;
    let mut total_time_decode_ns = 0;
    let runs = 3;

    for i in 0..runs {
        let _run_span =
            tracing::info_span!("Run Encode/Decode", run = i, vector_size = metadata.payload_size,)
                .entered();
        let mut now = Instant::now();
        let span_encode = tracing::info_span!("Encode").entered();
        let byte_code = encode::<T>(proto);
        span_encode.exit();
        total_time_encode_ns += now.elapsed().as_nanos();

        // duplicate work for now.
        metadata.byte_size = byte_code.as_ref().unwrap().len().try_into().unwrap();

        now = Instant::now();
        let span_decode = tracing::info_span!("Decode").entered();
        let _proto_out = decode::<T>(byte_code.as_ref().unwrap());
        span_decode.exit();
        total_time_decode_ns += now.elapsed().as_nanos();
    }

    metadata.encoding_time_ns = total_time_encode_ns / runs;
    metadata.decoding_time_ns = total_time_decode_ns / runs;
}

#[tracing::instrument]
fn measure_repeated_nested_test_message(n: u128, metadata: &mut SerializationMetadata) {
    let now = Instant::now();
    let proto = sdv_test_messages::create_repeated_nested_test_message();
    metadata.message_creation_time_ns = now.elapsed().as_nanos();

    measure_encode_decode::<RepeatedNestedTestMessage>(&proto, metadata);
}

fn spawn_execution_thread(running: Arc<AtomicBool>, _context: ContextRef) {
    thread::sleep(std::time::Duration::from_millis(3000));
    let _ = std::thread::spawn(move || {
        let k = 1000;
        let incr = 10; // increment in elements in vector
        let sleep_duration = std::time::Duration::from_millis(10);

        // Measure RepeatedTestMessage with 0 default value
        for n in 0..k {
            if running.load(Ordering::Relaxed) {
                let message_size = 1 + n * incr;
                {
                    let mut result = SerializationMetadata {
                        description: format!(
                            "[RepeatedNestedTestMessage] message size: {message_size}"
                        ),
                        payload_size: message_size,
                        ..Default::default()
                    };

                    measure_repeated_nested_test_message(message_size, &mut result);
                    debug!("{result}");
                }
            }
            std::thread::sleep(sleep_duration);
        }
        debug!("Done...");
    });
}
