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

#include "robustness_tester.h"

#include <netinet/in.h>

#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include <vsomeip/internal/logger.hpp>

constexpr vsomeip::service_t robustnessServiceId = 0x89;
constexpr vsomeip::instance_t robustnessInstanceId = 0x1;
constexpr vsomeip::method_t robustnessMethodId = 0x1224;

constexpr uint32_t METHOD_CALL_INTERVAL_MS = 1000;

static const std::string CUJ_PROP = "ROB_CUJ_NUM";

namespace virtual_ecu {

RobustnessTesterService::RobustnessTesterService(bool publisherMode)
    : AbstractService(
          SomeIpIdentifier{.serviceId = SIMPLE_EVENT_PUBLISHER_SERVICE_ID,
                           .instanceId = SIMPLE_EVENT_PUBLISHER_INSTANCE_ID,
                           .major = 1,
                           .minor = 0}),
      request_value(0), sdvInterfaceStarted(false), mStop(false),
      publisherMode(publisherMode), testPassed(true), toggle_counter(0) {}

RobustnessTesterService::~RobustnessTesterService() {}

EventMap RobustnessTesterService::getEvents() const {
  EventMap events = EventMap();
  const std::set<vsomeip::eventgroup_t> eventgroup = {
      SIMPLE_EVENT_PUBLISHER_EVENTGROUP};
  events[SIMPLE_EVENT_PUBLISHER_EVENT] = eventgroup;
  return events;
}

void RobustnessTesterService::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    vsomeip::service_t service, vsomeip::instance_t instance,
    bool is_available) {
  LOG_I(
      "RobustnessTesterService::onVsomeipAvailabilityChange() service id = %d",
      service);
  if (service == robustnessServiceId && instance == robustnessInstanceId) {
    if (is_available) {
      std::lock_guard lk(mRequestMutex);
      this->toggle_counter++;
      LOG_I("Toggle counter is %d", this->toggle_counter);
      sdvInterfaceStarted = true;
      mRequestCv.notify_one();
    } else {
      std::lock_guard lk(mRequestMutex);
      if (this->toggle_counter == 100) {
        this->mStop = true;
      }
      sdvInterfaceStarted = false;
    }
  }
}

void RobustnessTesterService::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &msg) {
  auto methodId = msg->get_method();
  auto payload = msg->get_payload();
  LOG_I("RobustnessTesterService::onVsomeipMessage(): method=%x", methodId);
  if (methodId == robustnessMethodId) {
    uint32_t number = 0;
    memcpy(&number, payload->get_data(), 4);
    number = ntohl(number);
    LOG_I("[SOME/IP Response] [RobustnessTesterService] Received response to "
          "DoubleNum with "
          "value %d",
          number);
    if (number != this->request_value * 2) {
      VSOMEIP_INFO << "Test failed: Expected " << this->request_value * 2
                   << ", got " << number;
      this->testPassed = false;
    }
    this->request_value++;
  } else {
    LOG_I("Received unknown message with ID %d", methodId);
  }
}

void RobustnessTesterService::onInit(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  if (publisherMode) {
    mPublishThread = std::thread(&RobustnessTesterService::publish_event, this,
                                 runtime, app);
  } else {
    mClientThread = std::thread(&RobustnessTesterService::request_service, this,
                                runtime, app);
  }
}

void RobustnessTesterService::onStop(
    std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  mStop = true;
  if (mPublishThread.joinable()) {
    mPublishThread.join();
  }
}

void RobustnessTesterService::publish_event(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  for (uint32_t i = 0; i < 1000 && !mStop; ++i) {
    if (i % 10 == 0) {
      VSOMEIP_INFO << "Restarting service, time " << (i / 10) + 1;
      app->stop_offer_service(this->getServiceId(), this->getInstanceId(),
                              this->getMajorVersion(), this->getMinorVersion());
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
      app->offer_service(this->getServiceId(), this->getInstanceId(),
                         this->getMajorVersion(), this->getMinorVersion());
      std::this_thread::sleep_for(std::chrono::milliseconds(450));
    }
    VSOMEIP_INFO << "Publishing value: " << i;

    std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
    std::vector<vsomeip::byte_t> payload_data;
    payload_data.resize(sizeof(uint32_t));
    uint32_t network_byte_order = htonl(i);
    memcpy(payload_data.data(), &network_byte_order, sizeof(uint32_t));

    payload->set_data(payload_data);

    app->notify(SIMPLE_EVENT_PUBLISHER_SERVICE_ID,
                SIMPLE_EVENT_PUBLISHER_INSTANCE_ID,
                SIMPLE_EVENT_PUBLISHER_EVENT, payload);

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
  VSOMEIP_INFO << "Finished publishing events.";
  app->stop_offer_service(this->getServiceId(), this->getInstanceId(),
                          this->getMajorVersion(), this->getMinorVersion());
}

std::shared_ptr<vsomeip::message> RobustnessTesterService::create_rpc_request(
    std::shared_ptr<vsomeip::runtime> runtime) {
  std::shared_ptr<vsomeip::message> request =
      runtime->create_request(/*use_tcp=*/true);
  request->set_service(robustnessServiceId);
  request->set_instance(robustnessInstanceId);
  request->set_interface_version(1);
  request->set_method(robustnessMethodId);
  return request;
}

void RobustnessTesterService::fill_payload(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::message> request, uint32_t value) {
  std::vector<vsomeip::byte_t> message_payload;

  uint32_t network_value = htonl(value);
  uint8_t byte_data[4];
  memcpy(byte_data, &network_value, sizeof(network_value));

  for (int i = 0; i < 4; ++i) {
    message_payload.push_back(byte_data[i]);
  }

  std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
  payload->set_data(message_payload);
  request->set_payload(payload);
}

void RobustnessTesterService::request_service(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  uint32_t value = this->request_value;
  while (!mStop) {
    std::unique_lock lk(mRequestMutex);
    mRequestCv.wait(lk, [this] { return sdvInterfaceStarted; });
    lk.unlock();

    while (true) {
      std::shared_ptr<vsomeip::message> request = create_rpc_request(runtime);
      fill_payload(runtime, request, value);

      VSOMEIP_INFO << "Sending Request to DoubleNum for value " << value;
      app->send(request);
      value++;
      std::this_thread::sleep_for(
          std::chrono::milliseconds(METHOD_CALL_INTERVAL_MS));

      std::unique_lock<std::mutex> inner_lock(mRequestMutex);
      if (!sdvInterfaceStarted || !mStop) {
        inner_lock.unlock();
        break;
      }
      inner_lock.unlock();
    }
  }
  bool passed = this->testPassed && this->request_value >= 100;
  VSOMEIP_INFO << "RPC robustness test ended, passed = " << passed;
}

std::vector<SomeIpIdentifier>
RobustnessTesterService::getRequestedServices() const {
  SomeIpIdentifier robustnessServer;
  robustnessServer.serviceId = robustnessServiceId;
  robustnessServer.instanceId = robustnessInstanceId;
  robustnessServer.major = 1;
  robustnessServer.minor = 0;

  return {robustnessServer};
}

} // namespace virtual_ecu

using namespace virtual_ecu;

uint32_t get_numeric_env_var(std::string const &var_key, long default_value) {
  char *var_value;
  var_value = getenv(var_key.c_str());
  if (var_value == NULL) {
    return default_value;
  }
  long long_value = std::atol(var_value);
  if (long_value == 30 || long_value == 31 || long_value == 33) {
    return long_value;
  } else {
    return default_value;
  }
}

bool is_publisher_mode() {
  uint32_t cuj = get_numeric_env_var(CUJ_PROP, 30);
  return cuj != 33;
}

int main() {
  VirtualEcuBase ecu = VirtualEcuBase(
      {std::make_shared<RobustnessTesterService>(is_publisher_mode())},
      SIMPLE_EVENT_PUBLISHER_SERVICE_NAME);
  ecu.start();
  return 0;
}