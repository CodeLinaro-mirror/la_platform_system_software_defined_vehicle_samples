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

//! Performance service bundle focusing on time analysis of proto encode/decode.

mod proto_encode_decode;

use crate::proto_encode_decode::PerformanceServiceBundle;
use sdv_lifecycle_client::register_service_bundle;

// Registers service bundle to receive lifecycle events.
register_service_bundle!(PerformanceServiceBundle);
