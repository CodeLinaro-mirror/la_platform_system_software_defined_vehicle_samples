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

#include "hey_tester.h"

#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>

namespace virtual_ecu {

static constexpr std::array<vsomeip::byte_t, 3> kBomUtf8 = {0xEF, 0xBB, 0xBF};

std::string read_utf_string_with_bom(vsomeip::byte_t *data,
                                     vsomeip::length_t len) {
  const uint8_t total_string_len = *data;
  if (total_string_len != len - sizeof(total_string_len)) {
    LOG_I("String's length is different from expected! (Expected: %d, Actual: "
          "%d).\n",
          total_string_len, len);
    return "";
  }
  data += sizeof(total_string_len);
  if (total_string_len < kBomUtf8.size() ||
      memcmp(data, kBomUtf8.data(), kBomUtf8.size()) != 0) {
    LOG_I("String's BOM does not match.\n");
    return "";
  }
  data += kBomUtf8.size();

  // Get the string's length in bytes
  const uint8_t real_length = total_string_len - kBomUtf8.size();

  return std::string(reinterpret_cast<const char *>(data), real_length);
}

std::vector<vsomeip::byte_t> write_utf_string_with_bom(std::string str) {
  std::vector<vsomeip::byte_t> array;
  // Prepend message with message length - as specified in the SOME/IP message
  // definition
  array.push_back(kBomUtf8.size() + str.size());
  array.insert(array.cend(), kBomUtf8.cbegin(), kBomUtf8.cend());
  array.insert(array.cend(), str.cbegin(), str.cend());
  return array;
}

HeyService::HeyService()
    : AbstractService(SomeIpIdentifier{.serviceId = HEY_SERVICE_ID,
                                       .instanceId = HEY_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}) {}

HeyService::~HeyService() {}

void HeyService::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    vsomeip::service_t, vsomeip::instance_t, bool) {}

void HeyService::onVsomeipMessage(std::shared_ptr<vsomeip::runtime>,
                                  std::shared_ptr<vsomeip::application>,
                                  const std::shared_ptr<vsomeip::message> &) {}

void HeyService::onVsomeipRequest(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app,
    const std::shared_ptr<vsomeip::message> &request) {
  auto received_payload = request->get_payload();
  auto method = request->get_method();
  LOG_I("HeyService::onVsomeipMessage(): type=0x%hx, method=0x%x, %i bytes",
        request->get_message_type(), method, received_payload->get_length());
  std::string name = read_utf_string_with_bom(received_payload->get_data(),
                                              received_payload->get_length());

  LOG_I("Received request for name %s", name.c_str());

  if (method == HELLO_SERVICE_METHOD_CAPS) {
    std::transform(name.begin(), name.end(), name.begin(),
                   [](char const &c) { return std::toupper(c); });
  }

  std::string response_str("Hey ");
  response_str += name;

  std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
  payload->set_data(write_utf_string_with_bom(response_str));

  std::shared_ptr<vsomeip::message> resp = runtime->create_response(request);
  resp->set_payload(payload);
  app->send(resp);
}

std::string HeyService::decode(const char *data, uint8_t size) {
  return std::string(data, size);
}

std::vector<vsomeip::method_t> HeyService::getMethods() const {
  return std::vector<vsomeip::method_t>(
      {HELLO_SERVICE_METHOD_NORMAL, HELLO_SERVICE_METHOD_CAPS});
}

EventMap HeyService::getEvents() const { return EventMap(); }

std::vector<SomeIpIdentifier> HeyService::getRequestedServices() const {
  return {};
}

void HeyService::onInit(std::shared_ptr<vsomeip::runtime>,
                        std::shared_ptr<vsomeip::application>) {}

void HeyService::onStop(std::shared_ptr<vsomeip::application>) {}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu =
      VirtualEcuBase({std::make_shared<HeyService>()}, HEY_SERVICE_NAME);
  ecu.start();
  return 0;
}