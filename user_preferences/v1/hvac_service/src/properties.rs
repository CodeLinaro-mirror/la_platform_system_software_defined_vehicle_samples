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

use protobuf::EnumOrUnknown;
use protobuf::MessageField;
use user_preferences_api::setting::setting::Value;
use user_preferences_api::setting::setting_with_constraints::Constraints;
use user_preferences_api::setting::{
    Int64Constraints, Setting, SettingDefinition, SettingKind, SettingWithConstraints,
};

pub(crate) const HVAC_SETTINGS_GROUP_NAME: &str = "HVAC";

pub(crate) const ENABLED: &str = "ENABLED";
pub(crate) const FAN_SPEED: &str = "FAN_SPEED";
pub(crate) const TEMPERATURE: &str = "TEMPERATURE";

pub(crate) fn hvac_enabled_definition() -> SettingDefinition {
    SettingDefinition {
        kind: EnumOrUnknown::new(SettingKind::PER_USER),
        setting_with_constraints: MessageField::some(SettingWithConstraints {
            setting: MessageField::some(Setting {
                key: ENABLED.to_string(),
                value: Some(Value::Bool(false)),
                ..Default::default()
            }),
            ..Default::default()
        }),
        ..Default::default()
    }
}

pub(crate) fn fan_speed_definition() -> SettingDefinition {
    SettingDefinition {
        kind: EnumOrUnknown::new(SettingKind::PER_USER),
        setting_with_constraints: MessageField::some(SettingWithConstraints {
            setting: MessageField::some(Setting {
                key: FAN_SPEED.to_string(),
                value: Some(Value::Int64(1)),
                ..Default::default()
            }),
            constraints: Some(Constraints::Int64Constraints(Int64Constraints {
                min_value: Some(1),
                max_value: Some(5),
                ..Default::default()
            })),
            ..Default::default()
        }),
        ..Default::default()
    }
}

pub(crate) fn temperature_definition() -> SettingDefinition {
    SettingDefinition {
        kind: EnumOrUnknown::new(SettingKind::PER_USER),
        setting_with_constraints: MessageField::some(SettingWithConstraints {
            setting: MessageField::some(Setting {
                key: TEMPERATURE.to_string(),
                value: Some(Value::Int64(16)),
                ..Default::default()
            }),
            constraints: Some(Constraints::Int64Constraints(Int64Constraints {
                min_value: Some(16),
                max_value: Some(32),
                ..Default::default()
            })),
            ..Default::default()
        }),
        ..Default::default()
    }
}
