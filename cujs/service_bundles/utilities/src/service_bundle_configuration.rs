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
//! CUJs service bundles runtime configurations.

use sdv::mw::SubscribeOptions;
use tokio::time;

/// Returns communication interval.
/// Can be used as publication or RPC communication period.
///
/// The interval is set as an unsigned integer system property with the name `var_name`.
///
/// System property and default_ms parameter should be in the range of 1ms and 100 seconds.
/// Otherwise, returns a default `3 seconds interval`.
pub fn get_communication_interval_or_default(var_name: &str, default_ms: u32) -> time::Interval {
    const DEFAULT_MS: u32 = 3_000;
    let ms = match get_property(var_name, default_ms) {
        // The interval should be in the range of 1ms and 100 seconds.
        interval if (1..=100_000).contains(&interval) => interval,
        // If the interval is not in the range return DEFAULT_MS.
        _ => DEFAULT_MS,
    };
    let mut interval = time::interval(time::Duration::from_millis(ms as u64));
    interval.set_missed_tick_behavior(time::MissedTickBehavior::Skip);
    interval
}

/// Returns amount of publications per interval.
/// The amount is set as an unsigned integer system property with the name `var_name`.
///
/// System property should be in the range from 1 to 2000 times.
/// Otherwise, or when the system property is empty, returns the default `1`.
pub fn get_publications_amount_per_interval(var_name: &str) -> usize {
    const DEFAULT: usize = 1;
    match get_property(var_name, DEFAULT) {
        // The publication amount should be in the range of 1 to 2000 times.
        amount if (1..=2_000).contains(&amount) => amount,
        // If the publication amount is not in the range return DEFAULT.
        _ => DEFAULT,
    }
}

/// Returns amount of publications per bundle execution.
/// The amount is set as an integer system property with the name `var_name`.
///
/// System property should be in the range from 0 to 1_000_000 times.
/// The default amount is 0, which means unlimited.
///
/// Otherwise, or when the system property is empty, returns the default unlimited (`0` value).
pub fn get_publications_amount_per_lifetime(var_name: &str) -> usize {
    const DEFAULT: usize = 0;
    match get_property(var_name, DEFAULT) {
        // The publication amount should be in the range of 1 to 1_000_000 times.
        amount if (1..=1_000_000).contains(&amount) => amount,
        // If the publication amount is not in the range return DEFAULT.
        _ => DEFAULT,
    }
}

/// Returns the VM name set by system property "persist.com.android.sdv.sample.bar.communication_partner_vm_name".
/// This VM name is used for connecting to the RPC server / publisher on the exact VM provided by this name.
///
/// If the system property is not set, the default VM name (empty string) is returned.
pub fn get_communication_partner_vm_name(var_name: &str) -> String {
    get_property::<String>(var_name, "".to_string())
}

/// Returns SubscribeOptions built using the VM name configured by `get_communication_partner_vm_name`.
pub fn get_subscribe_options(var_name: &str) -> SubscribeOptions {
    SubscribeOptions::builder()
        .vm_name(get_communication_partner_vm_name(var_name))
        .build()
        .expect("Could not build SubscribeOptions")
}

/// Returns the optional `load` vector of bytes.
/// The value of the load content is set as an integer system property with the name `value_var_name`.
/// The load size is set as an integer system property with the name `size_var_name`.
///
/// `value_var_name` system property should be in the range from 0 to u8::MAX (255).
/// Otherwise, the load is filled with the value `42`.
///
/// `size_var_name` system property should be in the range from 1 byte to 1MB.
/// Otherwise, or when the system property is empty, the load is empty.
pub fn create_load(value_var_name: &str, size_var_name: &str) -> Option<Vec<u8>> {
    match get_property(size_var_name, 0usize) {
        // Create a vector if size is not bigger than 1MB.
        load_size if (1..=1_000_000).contains(&load_size) => {
            Some(vec![get_property(value_var_name, 42); load_size])
        }
        // If the size not in the range return None.
        _ => None,
    }
}

/// Returns system property with the name `name` parsed as `T` type.
///
/// In case of any errors, returns `default`.
///
/// Example `get_property("persist.load_size", 10usz)`
pub fn get_property<T: std::str::FromStr + std::clone::Clone>(name: &str, default: T) -> T {
    get_property_or_none(name).unwrap_or(default)
}

/// Returns system property with the name `name` parsed as `T` type.
///
/// In case of any errors, returns `None`.
///
/// Example `get_property("persist.load_size", 10usz)`
pub fn get_property_or_none<T: std::str::FromStr + std::clone::Clone>(name: &str) -> Option<T> {
    match rustutils::android::system_properties::read(name) {
        Ok(Some(string_property)) => string_property.parse::<T>().ok(),
        _ => None,
    }
}
