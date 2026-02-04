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

mod subscription;

use google_sdv_telemetry_configurable_publisher::aidl::google::sdv::telemetry::configurable_publisher::ISubscriber::ISubscriber;

use subscription::RandomIntegerPublisherSubscription;

pub struct RandomIntegerPublisher {}

impl RandomIntegerPublisher {
    pub fn create_subscription(
        &self,
        subscriber: &binder::Strong<dyn ISubscriber>,
        _config: Option<&[u8]>,
    ) -> RandomIntegerPublisherSubscription {
        RandomIntegerPublisherSubscription::new(subscriber)
    }
}
