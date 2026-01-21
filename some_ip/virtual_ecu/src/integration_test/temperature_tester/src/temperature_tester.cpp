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

#include "temperature_tester.h"

#include <netinet/in.h>

#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <thread>

#include <vsomeip/internal/logger.hpp>

constexpr vsomeip::service_t requestedServiceId = 0x3450;
constexpr vsomeip::instance_t requestedInstanceId = 0x1;

constexpr vsomeip::eventgroup_t temperatureEventGroup = 0x2552;
constexpr vsomeip::event_t temperatureEvent = 0x1551;

namespace virtual_ecu {

TemperatureTesterService::TemperatureTesterService(
    std::shared_ptr<std::mutex> mutex,
    std::shared_ptr<std::condition_variable> conditionVariable)
    : AbstractService(
          SomeIpIdentifier{.serviceId = TEMPERATURE_TESTER_SERVICE_ID,
                           .instanceId = TEMPERATURE_TESTER_SERVICE_INSTANCE,
                           .major = 1,
                           .minor = 0}),
      mMutex(mutex), mConditionVariable(conditionVariable),
      received_from_first_publisher(false),
      received_from_second_publisher(false) {}

TemperatureTesterService::~TemperatureTesterService() {}

void TemperatureTesterService::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>,
    std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
    vsomeip::instance_t instance, bool available) {
  if (service == requestedServiceId && instance == requestedInstanceId &&
      available) {
    SomeIpIdentifier publishingService{.serviceId = requestedServiceId,
                                       .instanceId = requestedInstanceId,
                                       .major = 1,
                                       .minor = 0};
    subscribe(app, publishingService, temperatureEventGroup, temperatureEvent);
  }
}

void TemperatureTesterService::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &message) {
  auto payload = message->get_payload();
  auto event = message->get_method();

  if (event == temperatureEvent) {
    Temperature temperature = Temperature(payload);
    if (temperature.getPublisherId() == 1) {
      received_from_first_publisher = true;
    } else if (temperature.getPublisherId() == 2) {
      received_from_second_publisher = true;
    }
    if (received_from_first_publisher && received_from_second_publisher) {
      std::unique_lock cv_lock(*mMutex);
      mConditionVariable->notify_one();
    }
  }
}

bool TemperatureTesterService::testSuccess() {
  return received_from_first_publisher && received_from_second_publisher;
}

std::vector<SomeIpIdentifier>
TemperatureTesterService::getRequestedServices() const {
  SomeIpIdentifier service;
  service.serviceId = requestedServiceId;
  service.instanceId = requestedInstanceId;
  service.major = 1;
  service.minor = 0;
  return {service};
}

void TemperatureTesterService::onInit(
    std::shared_ptr<vsomeip::runtime>,
    std::shared_ptr<vsomeip::application> app) {
  SomeIpIdentifier publishingService{.serviceId = requestedServiceId,
                                     .instanceId = requestedInstanceId,
                                     .major = 1,
                                     .minor = 0};
  subscribe(app, publishingService, temperatureEventGroup, temperatureEvent);
}

void TemperatureTesterService::onStop(
    std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
}

/******************* Temperature **************/

Temperature::Temperature(const std::shared_ptr<vsomeip::payload> &payload) {
  auto payload_data = payload->get_data();
  if (payload->get_length() != 8) {
    LOG_E("TemperatureTester received payload with unexpected size! Expected "
          "payload of size "
          "8, got %u bytes!",
          payload->get_length());
    mData.publisher_id = 0;
    mData.value = 0;
  } else {
  }
  uint32_t publisher_id =
      ntohl(*(reinterpret_cast<uint32_t *>(&payload_data[0])));
  uint32_t temperature_bytes =
      *(reinterpret_cast<uint32_t *>(&payload_data[4]));
  mData.publisher_id = publisher_id;
  mData.value = (float)temperature_bytes;
}

} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  auto mutex = std::make_shared<std::mutex>();
  auto cv = std::make_shared<std::condition_variable>();
  auto temperature_tester =
      std::make_shared<TemperatureTesterService>(mutex, cv);
  VirtualEcuBase ecu =
      VirtualEcuBase({temperature_tester}, TEMPERATURE_TESTER_SERVICE_NAME);
  std::thread t1([&] {
    std::unique_lock cv_lock(*mutex);
    cv->wait_for(cv_lock, std::chrono::seconds(5), [&temperature_tester] {
      return temperature_tester->testSuccess();
    });
    ecu.stop();
  });
  ecu.start();
  t1.join();
  if (temperature_tester->testSuccess()) {
    VSOMEIP_INFO << "Received messages from 2 separate publishers";
    return 0;
  } else {
    VSOMEIP_INFO << "Test did not succeed";
    return 1;
  }
}