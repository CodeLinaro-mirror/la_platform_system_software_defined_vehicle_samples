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

#pragma once
#include <cstdint> // For uint64_t
#include <vector>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

// Creates SOME/IP serialised event of SinglePrimitiveField
std::vector<uint8_t>
create_single_primitive_field_event_payload(uint64_t counter);

// Parses SOME/IP serialised RPC request
bool parse_simulated_distribution_payload(const vsomeip::payload &payload,
                                          uint32_t &message_count,
                                          std::vector<uint32_t> &message_ids,
                                          std::vector<float> &probabilities);

// Creates SOME/IP serialised event of SeveralPrimitiveFields
std::vector<uint8_t> create_several_primitive_fields_payload(uint64_t counter);

// Creates SOME/IP serialised event of MultiplePrimitiveFields
std::vector<uint8_t> create_multiple_primitive_fields_payload(uint64_t counter);

// Creates SOME/IP serialised event of MixedFieldsSmall
std::vector<uint8_t> create_mixed_fields_small_payload(uint64_t counter);

// Creates SOME/IP serialised event of MixedFieldsMedium
std::vector<uint8_t> create_mixed_fields_medium_payload(uint64_t counter);

// Creates SOME/IP serialised event of MixedFieldsLarge
std::vector<uint8_t> create_mixed_fields_large_payload(uint64_t counter);

// Creates SOME/IP serialised event of MixedFieldsHuge
std::vector<uint8_t> create_mixed_fields_huge_payload(uint64_t counter);

} // namespace virtual_ecu