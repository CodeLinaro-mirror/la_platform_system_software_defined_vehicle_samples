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

use futures::future;
use futures::stream::BoxStream;
use futures::stream::StreamExt;
use log::info;
use protobuf::descriptor::FileDescriptorSet;
use protobuf::Message;
use protobuf::MessageFull;
use rand::random;
use sample_publisher_proto::sample_publisher::SampleMessage;
use sdv_telemetry_sdk_configurable_publisher_registry::codec::ProtobufCodec;
use sdv_telemetry_sdk_configurable_publisher_registry::Publisher;
use sdv_telemetry_sdk_configurable_publisher_registry::PublisherMetadata;
use sdv_telemetry_sdk_configurable_publisher_registry::PublisherName;
use tokio::sync::watch;
use tokio::time::sleep;
use tokio::time::Duration;
use tokio_stream::wrappers::WatchStream;

pub struct RandomIntegerPublisher {
    tx: watch::Sender<Option<SampleMessage>>,
}

impl RandomIntegerPublisher {
    pub fn new() -> Self {
        let (tx, _) = watch::channel(None);
        Self { tx }
    }

    pub fn start_publishing(&self) {
        let tx = self.tx.clone();
        tokio::spawn(async move {
            loop {
                let message =
                    SampleMessage { sample_data: random::<u8>().into(), ..Default::default() };
                info!("Publishing message: {message}");
                tx.send_replace(Some(message));

                sleep(Duration::from_secs(1)).await;
            }
        });
    }
}

impl Publisher for RandomIntegerPublisher {
    type MessageCodec = ProtobufCodec<SampleMessage>;
    type ConfigCodec = ();

    fn get_metadata(&mut self) -> PublisherMetadata {
        let message_descriptor = SampleMessage::descriptor();
        let file_descriptor_set = FileDescriptorSet {
            file: vec![message_descriptor.file_descriptor_proto().to_owned()],
            ..Default::default()
        };

        let mut metadata =
            PublisherMetadata::new("SampleService".parse::<PublisherName>().unwrap());
        metadata.file_descriptor_set = file_descriptor_set.write_to_bytes().unwrap();
        metadata.message_full_name = format!(".{}", message_descriptor.full_name());
        metadata.supports_on_demand_fetching = true;
        metadata
    }

    fn subscribe(&mut self, _config: Option<()>) -> BoxStream<'static, SampleMessage> {
        WatchStream::new(self.tx.subscribe()).filter_map(future::ready).boxed()
    }

    fn get_on_demand(&mut self, _config: Option<()>) -> Option<SampleMessage> {
        let message = self.tx.borrow().to_owned();
        if let Some(message) = &message {
            info!("Reporting latest message {message}");
        } else {
            info!("Reporting no latest message");
        }
        message
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    use googletest::expect_that;
    use googletest::matchers::eq;
    use googletest::matchers::none;
    use googletest::matchers::pat;
    use googletest::matchers::points_to;
    use googletest::matchers::pointwise;
    use googletest::matchers::some;
    use tokio::time::sleep;
    use tokio::time::Duration;

    #[sdv_telemetry_test_utils::timeout]
    #[tokio::test]
    #[googletest::test]
    async fn subscribe_success() {
        let mut publisher = RandomIntegerPublisher::new();
        let tx = publisher.tx.clone();

        let stream = publisher.subscribe(None);

        tokio::spawn(async move {
            for i in 1..=10 {
                tx.send_replace(Some(SampleMessage { sample_data: i, ..Default::default() }));
                sleep(Duration::from_millis(30)).await;
            }
        });

        let messages = stream.take(10).collect::<Vec<_>>().await;
        let message = publisher.get_on_demand(None);

        expect_that!(
            messages,
            pointwise!(|i| pat!(SampleMessage { sample_data: points_to(eq(i)), .. }), 1..=10)
        );
        expect_that!(message, some(pat!(SampleMessage { sample_data: eq(&10), .. })));
    }

    #[sdv_telemetry_test_utils::timeout]
    #[tokio::test]
    #[googletest::test]
    async fn get_on_demand_success() {
        let mut publisher = RandomIntegerPublisher::new();
        let tx = publisher.tx.clone();

        let message = publisher.get_on_demand(None);
        expect_that!(message, none());

        tx.send_replace(Some(SampleMessage { sample_data: 123, ..Default::default() }));
        let message = publisher.get_on_demand(None);
        expect_that!(message, some(pat!(SampleMessage { sample_data: eq(&123), .. })));
    }
}
