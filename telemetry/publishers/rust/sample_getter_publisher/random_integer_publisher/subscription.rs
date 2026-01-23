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

use log::info;
use sdv_telemetry_utils::atomic::SequenceNumberType;

use crate::random_integer_publisher::RandomIntegerPublisher;
use sdv_configurable_publisher_rust_wrapper::configurable_publisher_subscription::ConfigurablePublisherSubscription;
use std::sync::Weak;

pub struct RandomIntegerPublisherSubscription {
    publisher: Weak<RandomIntegerPublisher>,
    subscription_id: SequenceNumberType,
}

impl ConfigurablePublisherSubscription for RandomIntegerPublisherSubscription {
    fn unsubscribe(&self) {
        info!("Removing subscription {}", self.subscription_id);
        if let Some(publisher) = self.publisher.upgrade() {
            publisher.remove_subscription(self.subscription_id);
        }
    }
}

impl RandomIntegerPublisherSubscription {
    pub fn new(
        publisher: Weak<RandomIntegerPublisher>,
        subscription_id: SequenceNumberType,
    ) -> Self {
        info!("Creating subscription {subscription_id}");
        Self { publisher, subscription_id }
    }
}
