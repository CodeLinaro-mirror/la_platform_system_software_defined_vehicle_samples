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

#include "simulated_distribution_benchmark.h"

#include "payload_helpers.h"

#include <netinet/in.h> // ntohl

#include <vsomeip_log.h> // LOG_I, LOG_E macros

#include <cstdint> // For uint64_t, uint8_t
#include <vector>

namespace virtual_ecu {

bool parse_simulated_distribution_payload(const vsomeip::payload &payload,
                                          uint32_t &message_count,
                                          std::vector<uint32_t> &message_ids,
                                          std::vector<float> &probabilities) {
  message_ids.clear();
  probabilities.clear();

  const vsomeip::byte_t *data = payload.get_data();
  vsomeip::length_t len = payload.get_length();
  vsomeip::length_t current_pos = 0;
  constexpr uint8_t max_message_ids = 10;

  if (len < sizeof(uint32_t)) {
    LOG_E("Payload too short for message_count (need %zu, have %u).",
          sizeof(uint32_t), len);
    return false;
  }

  memcpy(&message_count, data, sizeof(uint32_t));
  message_count = ntohl(message_count);
  current_pos += sizeof(uint32_t);

  if (!payload_helpers::parse_int_array(data, len, current_pos, message_ids,
                                        max_message_ids)) {
    LOG_E("Failed to parse message_id array.");
    return false;
  }

  if (!payload_helpers::parse_float_array(data, len, current_pos, probabilities,
                                          max_message_ids)) {
    LOG_E("Failed to parse probability array or size mismatch.");
    return false;
  }

  // Optional: Check if there's unexpected extra data
  if (current_pos != len) {
    LOG_I("Payload has %u unexpected trailing bytes after parsing.",
          len - current_pos);
  }

  return true;
}

std::vector<uint8_t>
create_single_primitive_field_event_payload(const uint64_t counter) {
  std::vector<uint8_t> payload;
  payload.reserve(8); // counter

  payload_helpers::append_uint64_be(payload, counter);

  return payload;
}

std::vector<uint8_t> create_several_primitive_fields_payload(uint64_t counter) {
  std::vector<uint8_t> payload;
  payload.reserve(8 + 4 * 8); // counter + 4 * int64

  payload_helpers::append_uint64_be(payload, counter);
  for (int i = 0; i < 4; ++i) {
    payload_helpers::append_int64_be(payload,
                                     payload_helpers::generate_random_int64());
  }
  return payload;
}

std::vector<uint8_t>
create_multiple_primitive_fields_payload(uint64_t counter) {
  std::vector<uint8_t> payload;
  payload.reserve(8 + 11 * 8); // counter + 11 * int64

  payload_helpers::append_uint64_be(payload, counter);
  for (int i = 0; i < 11; ++i) {
    payload_helpers::append_int64_be(payload,
                                     payload_helpers::generate_random_int64());
  }
  return payload;
}

std::vector<uint8_t> create_mixed_fields_small_payload(uint64_t counter) {
  std::vector<uint8_t> payload;
  // counter (8) + 4*INT64 (32) + array_e (2 bytes len + 40*8 bytes data = 322)
  payload.reserve(8 + 4 * 8 + 2 + 40 * 8);

  payload_helpers::append_uint64_be(payload, counter);
  for (int i = 0; i < 4; ++i) {
    payload_helpers::append_int64_be(payload,
                                     payload_helpers::generate_random_int64());
  }
  // payload_e: LFS: TWO (from VSIDL), 40 elements
  payload_helpers::serialize_random_int64_array(payload, 2, 40);
  return payload;
}

std::vector<uint8_t> create_mixed_fields_medium_payload(uint64_t counter) {
  std::vector<uint8_t> payload;
  // counter (8) + 4*INT64 (32) +
  // array_e (2 bytes len + 40*8 bytes data = 322) +
  // array_f (2 bytes len + 64*8 bytes data = 514)
  payload.reserve(8 + 4 * 8 + (2 + 40 * 8) + (2 + 64 * 8));

  payload_helpers::append_uint64_be(payload, counter);
  for (int i = 0; i < 4; ++i) {
    payload_helpers::append_int64_be(payload,
                                     payload_helpers::generate_random_int64());
  }
  // payload_e: LFS: TWO (from VSIDL), 40 elements
  payload_helpers::serialize_random_int64_array(payload, 2, 40);
  // payload_f: LFS: TWO (from VSIDL), 64 elements
  payload_helpers::serialize_random_int64_array(payload, 2, 64);
  return payload;
}

std::vector<uint8_t> create_mixed_fields_large_payload(uint64_t counter) {
  std::vector<uint8_t> payload;
  // counter (8) + 4*INT64 (32) +
  // array_e (2 + 40*8 = 322) +
  // array_f (2 + 64*8 = 514) +
  // array_g (2 + 1000*8 = 8002)
  payload.reserve(8 + 4 * 8 + (2 + 40 * 8) + (2 + 64 * 8) + (2 + 1000 * 8));

  payload_helpers::append_uint64_be(payload, counter);
  for (int i = 0; i < 4; ++i) {
    payload_helpers::append_int64_be(payload,
                                     payload_helpers::generate_random_int64());
  }
  payload_helpers::serialize_random_int64_array(payload, 2, 40); // payload_e
  payload_helpers::serialize_random_int64_array(payload, 2, 64); // payload_f
  payload_helpers::serialize_random_int64_array(payload, 2, 1000);
  return payload;
}

std::vector<uint8_t> create_mixed_fields_huge_payload(uint64_t counter) {
  std::vector<uint8_t> payload;
  // counter (8) + 4*INT64 (32) +
  // array_e (2 + 40*8 = 322) +
  // array_f (2 + 64*8 = 514) +
  // array_g (2 + 1000*8 = 8002) +
  // array_h (4 + 10000*8 = 80004)
  payload.reserve(8 + 4 * 8 + (2 + 40 * 8) + (2 + 64 * 8) + (2 + 1000 * 8) +
                  (4 + 10000 * 8));

  payload_helpers::append_uint64_be(payload, counter);
  for (int i = 0; i < 4; ++i) {
    payload_helpers::append_int64_be(payload,
                                     payload_helpers::generate_random_int64());
  }
  payload_helpers::serialize_random_int64_array(payload, 2, 40);    // payload_e
  payload_helpers::serialize_random_int64_array(payload, 2, 64);    // payload_f
  payload_helpers::serialize_random_int64_array(payload, 2, 1000);  // payload_g
  payload_helpers::serialize_random_int64_array(payload, 4, 10000); // payload_h
  return payload;
}
} // namespace virtual_ecu
