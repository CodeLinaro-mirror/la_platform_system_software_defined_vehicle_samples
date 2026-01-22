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

#include "sdv_hello_client.h"

#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <cstdint>

static constexpr std::array<vsomeip::byte_t, 3> kBomUtf8 = {0xEF, 0xBB, 0xBF};

constexpr vsomeip::service_t requestedServiceId = 0x2321;
constexpr vsomeip::instance_t requestedInstanceId = 0x0001;
constexpr vsomeip::method_t requestedMethodId = 5000;

namespace virtual_ecu {
SdvHelloClient::SdvHelloClient()
    : AbstractService(
          SomeIpIdentifier{.serviceId = SDV_HELLO_CLIENT_SERVICE_ID,
                           .instanceId = SDV_HELLO_CLIENT_INSTANCE_ID,
                           .major = 1,
                           .minor = 0}) {}

void SdvHelloClient::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
    vsomeip::instance_t instance, bool is_available) {
  if (service == requestedServiceId && instance == requestedInstanceId &&
      is_available) {
    std::shared_ptr<vsomeip::message> request =
        runtime->create_request(/*use_tcp=*/true);
    request->set_service(requestedServiceId);
    request->set_instance(requestedInstanceId);
    request->set_interface_version(1);
    request->set_method(requestedMethodId);

    static constexpr std::string_view rpc_request_string =
        "SOME IP service"; // Must be in UTF-8 encoding

    std::vector<vsomeip::byte_t> message_payload =
        create_say_hello_request(rpc_request_string);

    // Create a payload which will be sent to the service.
    std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
    payload->set_data(message_payload);
    request->set_payload(payload);

    LOG_I("Sending Request");
    app->send(request);
  }
}

void SdvHelloClient::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &message) {
  auto methodId = message->get_method();
  if (methodId == requestedMethodId) {
    std::shared_ptr<vsomeip::payload> payload = message->get_payload();
    std::string response =
        read_utf_string_with_bom(payload->get_data(), payload->get_length());
    LOG_I("Received response: %s.", response.c_str());
  }
}

std::vector<SomeIpIdentifier> SdvHelloClient::getRequestedServices() const {
  SomeIpIdentifier service;
  service.serviceId = requestedServiceId;
  service.instanceId = requestedInstanceId;
  service.major = 1;
  service.minor = 0;
  return {service};
}

std::string SdvHelloClient::read_utf_string_with_bom(vsomeip::byte_t *data,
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
SdvHelloClient::create_say_hello_request(const std::string_view &request) {
  std::vector<vsomeip::byte_t> payload;
  payload.reserve(request.length() + kBomUtf8.size() + (sizeof(uint8_t) * 2));

  // Put overall size (string length in bytes + BOM size)
  const uint8_t ne_length = kBomUtf8.size() + request.length() + 1;
  payload.push_back(ne_length);

  payload.insert(payload.cend(), kBomUtf8.cbegin(), kBomUtf8.cend());
  payload.insert(payload.cend(), request.cbegin(), request.cend());
  payload.push_back('\0');
  return payload;
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase({std::make_shared<SdvHelloClient>()},
                                      SDV_HELLO_CLIENT_NAME);
  ecu.start();
  return 0;
}
