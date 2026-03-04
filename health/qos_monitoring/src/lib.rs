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
//! Qos monitoring sample
use log::info;
use sdv_lifecycle_client::register_service_bundle;
use std::mem;
use tokio::runtime::Builder;
use tokio::runtime::Runtime;

register_service_bundle!(QosMonitoredTopicSubscriberBundle);
struct QosMonitoredTopicSubscriberBundle {
    context: ContextRef,
    runtime: Option<Runtime>,
}

impl ServiceBundle for QosMonitoredTopicSubscriberBundle {
    fn new(context: ContextRef) -> Self {
        Self { context, runtime: None }
    }

    fn on_start(&mut self) {
        let fqin = self.context.get_self_fqin();
        info!("Hello World from {}. ", fqin);

        let runtime = Builder::new_multi_thread()
            .worker_threads(4)
            .thread_name("tokio-pool")
            .enable_all()
            .build()
            .unwrap();

        self.runtime = Some(runtime);
    }

    fn on_stop(&mut self) {
        info!("Stopping {}.", self.context.get_self_fqin());
        mem::take(&mut self.runtime).unwrap().shutdown_background();
    }
}
