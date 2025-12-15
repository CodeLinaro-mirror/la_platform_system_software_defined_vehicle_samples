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

//! Sample user preferences implementation

use crate::rpc_client_factory::RpcClientFactory;
use async_trait::async_trait;
use log::error;
use mockall::automock;
use sdv_comms::id::ServiceFqin;
use std::{
    collections::{HashMap, HashSet},
    sync::Arc,
};
use tokio::sync::Mutex;
use user_preferences_api::change_notifier::OnSettingsChangeRequest;
use user_preferences_api::setting::Setting as SettingProto;
use user_preferences_api::settings_group::SettingsGroupId;

#[automock]
#[async_trait]
pub trait SubscriptionsManager: Send + Sync {
    async fn register_subscriber(&self, group: SettingsGroupId, subscriber_fqin: ServiceFqin);
    async fn unregister_subscriber(&self, group: SettingsGroupId, subscriber_fqin: ServiceFqin);
    async fn notify_subscribers(
        &self,
        group: &SettingsGroupId,
        active_settings: &[SettingProto],
        pending_changes: &[SettingProto],
        persisted_settings: &[SettingProto],
    );
}

#[derive(Debug, Hash, PartialEq, Eq)]
struct SubscriptionKey {
    service_fqin: String,
    group_name: String,
}

impl From<SettingsGroupId> for SubscriptionKey {
    fn from(value: SettingsGroupId) -> Self {
        Self { group_name: value.name, service_fqin: value.service_fqin }
    }
}

pub struct SubscriptionsManagerImpl {
    rpc_client_factory: Arc<dyn RpcClientFactory>,
    subscribers: Mutex<HashMap<SubscriptionKey, HashSet<ServiceFqin>>>,
}

#[async_trait]
impl SubscriptionsManager for SubscriptionsManagerImpl {
    async fn register_subscriber(&self, group: SettingsGroupId, subscriber_fqin: ServiceFqin) {
        let mut subscribers = self.subscribers.lock().await;
        subscribers.entry(group.into()).or_default().insert(subscriber_fqin);
    }

    async fn unregister_subscriber(&self, group: SettingsGroupId, subscriber_fqin: ServiceFqin) {
        let mut subscribers = self.subscribers.lock().await;
        subscribers.entry(group.into()).and_modify(|f| {
            f.remove(&subscriber_fqin);
        });
    }

    async fn notify_subscribers(
        &self,
        group: &SettingsGroupId,
        active_settings: &[SettingProto],
        pending_changes: &[SettingProto],
        persisted_settings: &[SettingProto],
    ) {
        let subscribers = self.subscribers.lock().await;
        let subscribers = match subscribers.get(&group.clone().into()) {
            Some(x) => x,
            None => return,
        };

        for subscriber in subscribers {
            let client = match self
                .rpc_client_factory
                .new_change_notifier_client(
                    subscriber.get_sdv_package_name(),
                    subscriber.get_service_bundle_name(),
                )
                .await
            {
                Ok(client) => client,
                Err(err) => {
                    error!("Failed to create rpc client for {subscriber}: {err}");
                    continue;
                }
            };
            if let Err(err) = client
                .OnSettingsChange(&OnSettingsChangeRequest {
                    settings_group_id: Some(SettingsGroupId {
                        service_fqin: group.service_fqin.to_string(),
                        name: group.name.to_string(),
                        ..Default::default()
                    })
                    .into(),
                    active_settings: active_settings.to_vec(),
                    pending_changes: pending_changes.to_vec(),
                    persisted_settings: persisted_settings.to_vec(),
                    ..Default::default()
                })
                .await
            {
                error!(
                    "Failed to create notify {} of settings change: {}",
                    group.service_fqin, err
                );
            }
        }
    }
}

impl SubscriptionsManagerImpl {
    pub fn new(rpc_client_factory: Arc<dyn RpcClientFactory>) -> Self {
        Self { rpc_client_factory, subscribers: tokio::sync::Mutex::new(HashMap::new()) }
    }
}
