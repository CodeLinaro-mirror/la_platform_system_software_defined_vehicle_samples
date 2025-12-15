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

#![allow(missing_docs)]
use log::info;
use user_preferences_api::setting::{Setting, SettingDefinition, SettingWithConstraints};

pub fn print_setting_definition(settings_definitions: &[SettingDefinition]) {
    settings_definitions.iter().for_each(|definition| {
        let setting = definition.setting_with_constraints.clone().unwrap().setting.unwrap();

        let value = option_to_string(&setting.value);

        info!("Key {:<15}, Type: {:<10?}, Value: {:<10}", setting.key, definition.kind, value)
    });

    info!("\n\n");
}

pub fn print_settings_and_constraints(setting_with_constraints: &[SettingWithConstraints]) {
    setting_with_constraints.iter().for_each(|setting_with_constraint| {
        let setting: Setting = setting_with_constraint.setting.clone().unwrap();

        let value = option_to_string(&setting.value);
        let constraints = option_to_string(&setting_with_constraint.constraints);

        info!("Key {:<15}, Value: {:<10}, Constraint: {:<10?}", setting.key, value, constraints)
    });

    info!("\n\n");
}

pub fn print_settings(setting: &[Setting]) {
    setting.iter().for_each(|setting| {
        let value = option_to_string(&setting.value);
        info!("Key {:<15} Value: {:<10}", setting.key, value)
    });

    info!("\n\n");
}

fn option_to_string<T: std::fmt::Debug>(val: &Option<T>) -> String {
    match val {
        Some(x) => format!("{x:?}"),
        None => String::from("None"),
    }
}
