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

#include "sdv_hello_tester.h"

#include <getopt.h>
#include <stdio.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <iomanip>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>

constexpr vsomeip::service_t requestedServiceId = 0x3421;
constexpr vsomeip::instance_t requestedInstanceId = 0x0001;
constexpr vsomeip::method_t requestedMethodId = 5000;

namespace virtual_ecu {

static constexpr std::array<vsomeip::byte_t, 3> kBomUtf8 = {0xEF, 0xBB, 0xBF};

std::string read_string_with_bom(vsomeip::byte_t *data, vsomeip::length_t len) {
  if (len < sizeof(uint8_t)) {
    LOG_E("Wrong payload size. Received %d bytes\n", len);
    return "";
  }

  const uint8_t total_string_len = data[0];

  if (total_string_len != len - sizeof(total_string_len)) {
    LOG_E("Wrong string size. Expected %d bytes, got %lu\n", total_string_len,
          len - sizeof(total_string_len));
    return "";
  }
  data += sizeof(total_string_len);
  if (total_string_len < kBomUtf8.size() ||
      memcmp(data, kBomUtf8.data(), kBomUtf8.size()) != 0) {
    LOG_E("String's BOM does not match.\n");
    return "";
  }
  data += kBomUtf8.size();

  // Get the string's length in bytes
  const uint8_t real_length = total_string_len - kBomUtf8.size();

  return std::string(reinterpret_cast<const char *>(data), real_length);
}

SdvHelloTester::SdvHelloTester(
    std::string name, std::shared_ptr<std::mutex> mutex,
    std::shared_ptr<std::condition_variable> conditionVariable)
    : AbstractService(
          SomeIpIdentifier{.serviceId = SDV_HELLO_TESTER_SERVICE_ID,
                           .instanceId = SDV_HELLO_TESTER_INSTANCE_ID,
                           .major = 1,
                           .minor = 0}),
      mName(name), mMutex(mutex), mConditionVariable(conditionVariable),
      mLastReceived("") {}

SdvHelloTester::~SdvHelloTester() {}

void SdvHelloTester::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
    vsomeip::instance_t instance, bool is_available) {
  LOG_I("SdvHelloTester::onVsomeipAvailabilityChange: service availability "
        "changed 0x%x.0x%x -> "
        "%s",
        service, instance, is_available ? "available" : "NOT available");

  if (service == requestedServiceId && instance == requestedInstanceId &&
      is_available) {
    send_hello(runtime, app);
  }
}

void SdvHelloTester::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &msg) {
  LOG_I("SdvHelloTester::onVsomeipMessage: type=0x%hhx",
        msg->get_message_type());
  auto received_payload = msg->get_payload();
  auto method = msg->get_method();
  if (method == requestedMethodId) {
    mLastReceived = read_string_with_bom(received_payload->get_data(),
                                         received_payload->get_length());

    LOG_I("SdvHelloTester::onVsomeipMessage(): %i bytes -> '%s'",
          received_payload->get_length(), mLastReceived.c_str());

    std::unique_lock cv_lock(*mMutex);
    mConditionVariable->notify_one();
  }
}

void SdvHelloTester::onVsomeipRequest(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &) {}

void SdvHelloTester::send_hello(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app) {
  std::shared_ptr<vsomeip::message> request = runtime->create_request(true);
  request->set_service(requestedServiceId);
  request->set_instance(requestedInstanceId);
  request->set_method(requestedMethodId);
  request->set_interface_version(1);

  std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();

  std::vector<vsomeip::byte_t> message_payload;
  message_payload.reserve(mName.size() + kBomUtf8.size() + 2);

  // Put overall size (string length in bytes + BOM size)
  const uint8_t ne_length =
      static_cast<uint8_t>(mName.size() + kBomUtf8.size() + 1);
  message_payload.push_back(ne_length);

  message_payload.insert(message_payload.cend(), kBomUtf8.cbegin(),
                         kBomUtf8.cend());
  message_payload.insert(message_payload.cend(), mName.cbegin(), mName.cend());
  message_payload.push_back('\0');

  payload->set_data(message_payload);
  request->set_payload(payload);
  request->set_payload(payload);

  LOG_I("Sending: %s", mName.c_str());
  app->send(request);
}

std::vector<vsomeip::method_t> SdvHelloTester::getMethods() const { return {}; }

EventMap SdvHelloTester::getEvents() const { return {}; }

void SdvHelloTester::onInit(std::shared_ptr<vsomeip::runtime>,
                            std::shared_ptr<vsomeip::application>) {}
void SdvHelloTester::onStop(std::shared_ptr<vsomeip::application>) {}

std::vector<SomeIpIdentifier> SdvHelloTester::getRequestedServices() const {
  SomeIpIdentifier service;
  service.serviceId = requestedServiceId;
  service.instanceId = requestedInstanceId;
  service.major = 1;
  service.minor = 0;
  return {service};
}

std::string SdvHelloTester::getLastReceived() { return mLastReceived; };
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  auto mutex = std::make_shared<std::mutex>();
  auto cv = std::make_shared<std::condition_variable>();
  auto sdv_hello_tester =
      std::make_shared<SdvHelloTester>("Integration test", mutex, cv);
  VirtualEcuBase ecu =
      VirtualEcuBase({sdv_hello_tester}, SDV_HELLO_TESTER_NAME);
  std::thread t1([&] {
    std::unique_lock cv_lock(*mutex);
    cv->wait(cv_lock, [&sdv_hello_tester] {
      return sdv_hello_tester->getLastReceived().size() > 0;
    });
    ecu.stop();
  });
  ecu.start();
  t1.join();
  if (sdv_hello_tester->getLastReceived().find("SDV Hello Integration test") !=
      std::string::npos) {
    return 0;
  } else {
    return 1;
  }
}
