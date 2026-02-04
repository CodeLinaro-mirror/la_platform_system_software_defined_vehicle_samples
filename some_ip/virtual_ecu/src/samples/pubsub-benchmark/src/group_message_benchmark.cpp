// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "group_message_benchmark.h"

#include "payload_helpers.h"

namespace virtual_ecu {

using namespace virtual_ecu::payload_helpers;

std::vector<uint8_t> create_group_message_payload(uint32_t timestamp) {
  std::vector<uint8_t> payload;
  payload.reserve(84);

  // event_part
  // wheelDirectionFR
  append_uint8(payload, 0);             // wheelDirectionFRValueState
  append_uint8(payload, 0);             // wheelDirectionFR
  append_uint32_be(payload, timestamp); // wheelDirectionFRTimestamp

  // event_part
  // wheelDirectionFL
  append_uint8(payload, 0);             // wheelDirectionFLValueState
  append_uint8(payload, 0);             // wheelDirectionFL
  append_uint32_be(payload, timestamp); // wheelDirectionFLTimestamp

  // event_part
  // wheelDirectionRR
  append_uint8(payload, 0);             // wheelDirectionRRValueState
  append_uint8(payload, 0);             // wheelDirectionRR
  append_uint32_be(payload, timestamp); // wheelDirectionRRTimestamp

  // event_part
  // wheelDirectionRL
  append_uint8(payload, 0);             // wheelDirectionRLValueState
  append_uint8(payload, 0);             // wheelDirectionRL
  append_uint32_be(payload, timestamp); // wheelDirectionRLTimestamp

  // event_part
  // wheelSpeedFR
  append_uint8(payload, 0);             // wheelSpeedFRValueState
  append_float32_be(payload, 0.0f);     // wheelSpeedFR
  append_uint32_be(payload, timestamp); // wheelSpeedFRTimestamp

  // event_part
  // wheelSpeedFL
  append_uint8(payload, 0);             // wheelSpeedFLValueState
  append_float32_be(payload, 0.0f);     // wheelSpeedFL
  append_uint32_be(payload, timestamp); // wheelSpeedFLTimestamp

  // event_part
  // wheelSpeedRR
  append_uint8(payload, 0);             // wheelSpeedRRValueState
  append_float32_be(payload, 0.0f);     // wheelSpeedRR
  append_uint32_be(payload, timestamp); // wheelSpeedRRTimestamp

  // event_part
  // wheelSpeedRL
  append_uint8(payload, 0);             // wheelSpeedRLValueState
  append_float32_be(payload, 0.0f);     // wheelSpeedRL
  append_uint32_be(payload, timestamp); // wheelSpeedRLTimestamp

  // event_part
  // wheelTopFR
  append_uint8(payload, 0);             // wheelTopFRValueState
  append_uint8(payload, 0);             // wheelTopFR
  append_uint32_be(payload, timestamp); // wheelTopFRTimestamp

  // event_part
  // wheelTopFL
  append_uint8(payload, 0);             // wheelTopFLValueState
  append_uint8(payload, 0);             // wheelTopFL
  append_uint32_be(payload, timestamp); // wheelTopFLTimestamp

  // event_part
  // wheelTopRR
  append_uint8(payload, 0);             // wheelTopRRValueState
  append_uint8(payload, 0);             // wheelTopRR
  append_uint32_be(payload, timestamp); // wheelTopRRTimestamp

  // event_part
  // wheelTopRL
  append_uint8(payload, 0);             // wheelTopRLValueState
  append_uint8(payload, 0);             // wheelTopRL
  append_uint32_be(payload, timestamp); // wheelTopRLTimestamp

  return payload;
}

} // namespace virtual_ecu