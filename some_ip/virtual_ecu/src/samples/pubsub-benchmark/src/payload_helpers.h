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

#ifndef SAMPLES_PUBSUB_BENCHMARK_SRC_PAYLOAD_HELPERS_H_
#define SAMPLES_PUBSUB_BENCHMARK_SRC_PAYLOAD_HELPERS_H_

#include <cstdint>
#include <vector>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {
namespace payload_helpers {

int64_t generate_random_int64();

void append_bytes(std::vector<uint8_t> &payload, const void *data, size_t size);
void append_uint8(std::vector<uint8_t> &payload, uint8_t val);
void append_uint16_be(std::vector<uint8_t> &payload, uint16_t val);
void append_uint32_be(std::vector<uint8_t> &payload, uint32_t val);
void append_uint64_be(std::vector<uint8_t> &payload, uint64_t val);
void append_int64_be(std::vector<uint8_t> &payload, int64_t val);
void append_float32_be(std::vector<uint8_t> &payload, float val);

bool parse_int_array(const vsomeip::byte_t *data, vsomeip::length_t total_len,
                     vsomeip::length_t &current_pos,
                     std::vector<uint32_t> &out_array, uint8_t max_elements);

bool parse_float_array(const vsomeip::byte_t *data, vsomeip::length_t total_len,
                       vsomeip::length_t &current_pos,
                       std::vector<float> &out_array, uint8_t max_elements);

void serialize_random_int64_array(std::vector<uint8_t> &payload,
                                  size_t length_field_num_bytes,
                                  uint16_t num_elements);

} // namespace payload_helpers
} // namespace virtual_ecu

#endif // SAMPLES_PUBSUB_BENCHMARK_SRC_PAYLOAD_HELPERS_H_
