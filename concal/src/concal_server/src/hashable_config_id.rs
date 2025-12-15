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

use concal_api::configuration::ConfigId;
use concal_api::service_fqin::ServiceFqin;

use std::hash::Hash;
use std::string::String;

fn fqin_str(fqin: ServiceFqin) -> String {
    fqin.vm_name + &fqin.package_name + &fqin.service_name + &fqin.instance_name
}

#[derive(Debug, Hash, PartialEq, Eq, Clone)]
pub struct HashableConfigId {
    service_fqin: String,
    config_name: String,
}

impl HashableConfigId {
    pub fn fields(&self) -> Vec<String> {
        vec![self.service_fqin.clone(), self.config_name.clone()]
    }
    pub fn contains_empty_fields(&self) -> bool {
        self.service_fqin.is_empty() || self.config_name.is_empty()
    }
}

impl From<ConfigId> for HashableConfigId {
    fn from(value: ConfigId) -> Self {
        HashableConfigId {
            service_fqin: fqin_str(value.service_fqin.unwrap()),
            config_name: value.config_name,
        }
    }
}
