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

#include "hello_service.h"

#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <cstdint>

constexpr vsomeip::method_t offeredMethodId = 0x1000;

static constexpr std::array<vsomeip::byte_t, 3> kBomUtf8 = {0xEF, 0xBB, 0xBF};
static constexpr std::string_view kGreetingsPrefix =
    "Hello "; // Must be in UTF-8 encoding

namespace virtual_ecu {
HelloService::HelloService()
    : AbstractService(SomeIpIdentifier{.serviceId = HELLO_SAMPLE_SERVICE_ID,
                                       .instanceId = HELLO_SAMPLE_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}) {}

void HelloService::onVsomeipRequest(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app,
    const std::shared_ptr<vsomeip::message> &request) {
  auto methodId = request->get_method();
  if (methodId == offeredMethodId) {
    std::shared_ptr<vsomeip::payload> payload = request->get_payload();
    std::string name =
        read_utf_string_with_bom(payload->get_data(), payload->get_length());
    LOG_I("Hello %s.", name.c_str());

    // Create a payload which will be sent back to the client
    std::shared_ptr<vsomeip::message> resp = runtime->create_response(request);
    std::shared_ptr<vsomeip::payload> resp_pl = runtime->create_payload();

    auto response_payload = create_say_hello_payload(name);

    resp_pl->set_data(response_payload);
    resp->set_payload(resp_pl);

    // Send the response back
    app->send(resp);
  }
}

std::vector<vsomeip::method_t> HelloService::getMethods() const {
  return {offeredMethodId};
}

std::string HelloService::read_utf_string_with_bom(vsomeip::byte_t *data,
                                                   vsomeip::length_t len) {
  if (len < sizeof(uint8_t)) {
    LOG_E("Wrong payload size. Received %d bytes", len);
    return "";
  }

  const uint8_t total_string_len = data[0];

  if (total_string_len != len - sizeof(total_string_len)) {
    LOG_E("Wrong string size. Expected %d bytes, got %lu", total_string_len,
          len - sizeof(total_string_len));
    return "";
  }
  data += sizeof(total_string_len);
  if (total_string_len < kBomUtf8.size() ||
      memcmp(data, kBomUtf8.data(), kBomUtf8.size()) != 0) {
    LOG_E("String's BOM does not match.");
    return "";
  }
  data += kBomUtf8.size();

  // Get the string's length in bytes
  const uint8_t real_length = total_string_len - kBomUtf8.size();
  return std::string(reinterpret_cast<const char *>(data), real_length);
}

std::vector<vsomeip::byte_t>
HelloService::create_say_hello_payload(const std::string &name) {
  std::vector<vsomeip::byte_t> payload;
  const auto result_string_length = name.length() + kGreetingsPrefix.size();
  payload.reserve(result_string_length + kBomUtf8.size() +
                  (sizeof(uint8_t) * 2));

  // Put overall size (string length in bytes + BOM size)
  const uint8_t ne_length = result_string_length + kBomUtf8.size();
  payload.push_back(ne_length);

  // Put BOM
  payload.insert(payload.cend(), kBomUtf8.cbegin(), kBomUtf8.cend());

  // Put greetings prefix string
  payload.insert(payload.cend(), kGreetingsPrefix.cbegin(),
                 kGreetingsPrefix.cend());

  // Put initial string from the request
  payload.insert(payload.cend(), name.cbegin(), name.cend());
  payload.push_back('\0');

  return payload;
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase({std::make_shared<HelloService>()},
                                      HELLO_SAMPLE_SERVICE_NAME);
  ecu.start();
  return 0;
}
