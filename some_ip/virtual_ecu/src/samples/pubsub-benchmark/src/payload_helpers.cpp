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

#include "payload_helpers.h"

#include <netinet/in.h> // ntohl

#include <endian.h>      // htobe64
#include <vsomeip_log.h> // LOG_I, LOG_E macros

#include <cinttypes> // For PRIu64
#include <cstdint>   // For uint64_t, uint8_t
#include <limits>    // For std::numeric_limits
#include <random>    // For std::mt19937, std::uniform_int_distribution
#include <vector>

namespace virtual_ecu {
namespace payload_helpers {

namespace {

// Helper for random number generation
std::mt19937 &get_random_generator() {
  // Seed once per thread for better randomness and thread safety
  static thread_local std::mt19937 gen(std::random_device{}());
  return gen;
}

} // namespace

int64_t generate_random_int64() {
  std::uniform_int_distribution<int64_t> distrib(
      std::numeric_limits<int64_t>::min(), std::numeric_limits<int64_t>::max());
  return distrib(get_random_generator());
}

// Helper to append raw bytes to payload
void append_bytes(std::vector<uint8_t> &payload, const void *data,
                  size_t size) {
  const uint8_t *bytes = static_cast<const uint8_t *>(data);
  payload.insert(payload.end(), bytes, bytes + size);
}

void append_uint8(std::vector<uint8_t> &payload, uint8_t val) {
  payload.push_back(val);
}

void append_uint16_be(std::vector<uint8_t> &payload, uint16_t val) {
  uint16_t val_be = htobe16(val);
  append_bytes(payload, &val_be, sizeof(val_be));
}

void append_uint32_be(std::vector<uint8_t> &payload, uint32_t val) {
  uint32_t val_be = htobe32(val);
  append_bytes(payload, &val_be, sizeof(val_be));
}

void append_uint64_be(std::vector<uint8_t> &payload, uint64_t val) {
  uint64_t val_be = htobe64(val);
  append_bytes(payload, &val_be, sizeof(val_be));
}

void append_int64_be(std::vector<uint8_t> &payload, int64_t val) {
  // htobe64 converts uint64_t, but bit pattern for int64_t is preserved
  uint64_t val_unsigned = 0;
  memcpy(&val_unsigned, &val, sizeof(val));
  uint64_t val_be_unsigned = htobe64(val_unsigned);
  append_bytes(payload, &val_be_unsigned, sizeof(val_be_unsigned));
}

void append_float32_be(std::vector<uint8_t> &payload, float val) {
  uint32_t as_int;
  memcpy(&as_int, &val, sizeof(as_int));
  append_uint32_be(payload, as_int);
}

// Helper function (could be in anonymous namespace or static member)
bool parse_int_array(
    const vsomeip::byte_t *data, vsomeip::length_t total_len,
    vsomeip::length_t &current_pos, // Pass by reference to update position
    std::vector<uint32_t> &out_array, uint8_t max_elements) {
  // Check for length byte
  if (current_pos + sizeof(uint8_t) > total_len) {
    LOG_E("Payload too short for int array length byte (need %zu, have %u).",
          sizeof(uint8_t), total_len - current_pos);
    return false;
  }

  uint8_t array_len_bytes = data[current_pos];
  current_pos += sizeof(uint8_t);

  uint8_t num_elements = array_len_bytes / sizeof(uint32_t);

  if (num_elements > max_elements) {
    LOG_E("Received %u int elements, exceeding the maximum limit of %u.",
          num_elements, max_elements);
    return false;
  }

  if (current_pos + array_len_bytes > total_len) {
    LOG_E("Payload too short for %u int elements (expected %u bytes, have %u).",
          num_elements, array_len_bytes, total_len - current_pos);
    return false;
  }

  out_array.clear();
  out_array.reserve(num_elements);
  for (uint8_t i = 0; i < num_elements; ++i) {
    uint32_t val_net;
    memcpy(&val_net, &data[current_pos], sizeof(uint32_t));
    out_array.push_back(
        ntohl(val_net)); // Convert from network to host byte order
    current_pos += sizeof(uint32_t);
  }
  return true;
}

// Helper function (could be in anonymous namespace or static member)
bool parse_float_array(
    const vsomeip::byte_t *data, vsomeip::length_t total_len,
    vsomeip::length_t &current_pos, // Pass by reference to update position
    std::vector<float> &out_array, uint8_t max_elements) {
  if (current_pos + sizeof(uint8_t) > total_len) {
    LOG_E("Payload too short for float array length byte (need %zu, have %u).",
          sizeof(uint8_t), total_len - current_pos);
    return false;
  }

  uint8_t array_len_bytes = data[current_pos];
  current_pos += sizeof(uint8_t);

  uint8_t num_elements = array_len_bytes / sizeof(float);

  if (num_elements > max_elements) {
    LOG_E("Received %u int elements, exceeding the maximum limit of %u.",
          num_elements, max_elements);
    return false;
  }

  vsomeip::length_t expected_bytes =
      static_cast<vsomeip::length_t>(num_elements) * sizeof(float);
  if (current_pos + expected_bytes > total_len) {
    LOG_E(
        "Payload too short for %u float elements (expected %u bytes, have %u).",
        num_elements, expected_bytes, total_len - current_pos);
    return false;
  }

  out_array.clear();
  out_array.reserve(num_elements);
  for (uint8_t i = 0; i < num_elements; ++i) {
    // 1. Read the 4 bytes from the network buffer into an integer type.
    uint32_t val_net;
    memcpy(&val_net, &data[current_pos], sizeof(uint32_t));

    // 2. Convert the integer from network byte order to host byte order.
    uint32_t val_host_int = ntohl(val_net);

    // 3. Reinterpret the bits of the host-order integer as a float.
    float val;
    memcpy(&val, &val_host_int, sizeof(float));

    LOG_I("Adding float %f to array.", val);
    out_array.push_back(val);
    current_pos += sizeof(float);
  }
  return true;
}

void serialize_random_int64_array(std::vector<uint8_t> &payload,
                                  size_t length_field_num_bytes,
                                  uint16_t num_elements) {
  uint64_t total_data_bytes =
      static_cast<uint64_t>(num_elements) * sizeof(int64_t);

  if (length_field_num_bytes == 1) {
    if (total_data_bytes > std::numeric_limits<uint8_t>::max()) {
      LOG_E("Total data bytes %" PRIu64
            " (for %u elements) exceeds max for 1-byte length field.",
            total_data_bytes, num_elements);
      // Or throw an exception, or cap at max. For now, log and proceed with
      // truncation. Best practice: Ensure num_elements is validated by caller.
    }
    append_uint8(payload, static_cast<uint8_t>(total_data_bytes));
  } else if (length_field_num_bytes == 2) {
    if (total_data_bytes > std::numeric_limits<uint16_t>::max()) {
      LOG_E("Total data bytes %" PRIu64
            " (for %u elements) exceeds max for 2-byte length field.",
            total_data_bytes, num_elements);
      // Or throw an exception, or cap at max.
    }
    append_uint16_be(payload, static_cast<uint16_t>(total_data_bytes));
  } else if (length_field_num_bytes == 4) {
    if (total_data_bytes > std::numeric_limits<uint32_t>::max()) {
      LOG_E("Total data bytes %" PRIu64
            " (for %u elements) exceeds max for 4-byte length field.",
            total_data_bytes, num_elements);
      // Or throw an exception, or cap at max.
    }
    append_uint32_be(payload, static_cast<uint32_t>(total_data_bytes));
  } else {
    LOG_E(
        "Unsupported length_field_num_bytes: %zu for int64 array serialization",
        length_field_num_bytes);
    return; // Or throw
  }

  std::uniform_int_distribution<int64_t> distrib(
      std::numeric_limits<int64_t>::min(), std::numeric_limits<int64_t>::max());
  auto &gen = get_random_generator();

  for (uint16_t i = 0; i < num_elements; ++i) {
    append_int64_be(payload, distrib(gen));
  }
}

} // namespace payload_helpers
} // namespace virtual_ecu
