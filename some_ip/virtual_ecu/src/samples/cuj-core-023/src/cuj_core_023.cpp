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

#include "cuj_core_023.h"

#include <netinet/in.h>

#include <stdlib.h>
#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <thread>

constexpr vsomeip::service_t cuj23SdvInterfaceServiceId = 0x48;
constexpr vsomeip::service_t cuj23SdvPublicationServiceId = 0x49;
constexpr vsomeip::instance_t cuj23SdvInstanceId = 0x0001;

constexpr vsomeip::event_t kSubscribeCuj23SdvEvent = 54;
constexpr vsomeip::eventgroup_t kSubscribeCuj23SdvEventGroup = 0x491;
constexpr vsomeip::method_t kCuj23SdvMethod = 0x1600;

constexpr vsomeip::method_t offeredMethodId = 0x1500;

constexpr uint32_t PUBLISH_INTERVAL_MS = 1000;
constexpr uint32_t METHOD_CALL_INTERVAL_MS = 1100;

namespace virtual_ecu {

CujCore023Service::CujCore023Service(uint32_t initial_value,
                                     uint32_t initial_request_value)
    : AbstractService(SomeIpIdentifier{.serviceId = CUJ_CORE_023_SERVICE_ID,
                                       .instanceId = CUJ_CORE_023_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}),
      mCujEvent(initial_value), mInitialRequestValue(initial_request_value),
      sdvInterfaceStarted(false), mTerminate(false) {}

CujCore023Service::~CujCore023Service() {}

void CujCore023Service::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>,
    std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
    vsomeip::instance_t instance, bool is_available) {
  if (service == cuj23SdvPublicationServiceId &&
      instance == cuj23SdvInstanceId && is_available) {
    SomeIpIdentifier publishingService{.serviceId =
                                           cuj23SdvPublicationServiceId,
                                       .instanceId = cuj23SdvInstanceId,
                                       .major = 1,
                                       .minor = 0};
    subscribe(app, publishingService, kSubscribeCuj23SdvEventGroup,
              kSubscribeCuj23SdvEvent);
  } else if (service == cuj23SdvInterfaceServiceId &&
             instance == cuj23SdvInstanceId && is_available) {
    std::lock_guard lk(mRequestMutex);
    sdvInterfaceStarted = true;
    mRequestCv.notify_one();
  }
}

void CujCore023Service::onVsomeipRequest(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app,
    const std::shared_ptr<vsomeip::message> &request) {
  auto methodId = request->get_method();
  if (methodId == offeredMethodId) {
    std::shared_ptr<vsomeip::payload> payload = request->get_payload();
    uint32_t number = 0;
    memcpy(&number, payload->get_data(), 4);
    number = ntohl(number);

    LOG_I("[SOME/IP Request] [CujCore23SomeIpPayload] Received request to "
          "double num with "
          "value %d",
          number);

    // Create a payload which will be sent back to the client
    std::shared_ptr<vsomeip::message> resp = runtime->create_response(request);
    std::shared_ptr<vsomeip::payload> resp_pl = runtime->create_payload();

    // Double the value
    number = number << 1;
    number = htonl(number);
    std::vector<vsomeip::byte_t> resp_data;

    uint8_t serialized_response[4];
    memcpy(serialized_response, &number, sizeof(number));
    for (int i = 0; i < 4; ++i) {
      resp_data.push_back(serialized_response[i]);
    }

    resp_pl->set_data(resp_data);
    resp->set_payload(resp_pl);

    // Send the response back
    app->send(resp);
  }
}

std::vector<vsomeip::method_t> CujCore023Service::getMethods() const {
  return {offeredMethodId};
}

void CujCore023Service::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &msg) {
  auto methodId = msg->get_method();
  auto payload = msg->get_payload();
  LOG_I("CujCore23Service::onVsomeipMessage(): method=%x", methodId);
  if (methodId == kSubscribeCuj23SdvEvent) {
    uint32_t number = 0;
    memcpy(&number, payload->get_data(), 4);
    number = ntohl(number);
    LOG_I("[EVENT SUBSCRIBER] [CujCore23SdvPayload] Received payload with "
          "value %d",
          number);
  } else if (methodId == kCuj23SdvMethod) {
    uint32_t number = 0;
    memcpy(&number, payload->get_data(), 4);
    number = ntohl(number);
    LOG_I("[SOME/IP Response] [CujCore23SdvPayload] Received response to Add "
          "Ten with value %d",
          number);
  } else {
    LOG_I("Received unknown message with ID %d", methodId);
  }
}

std::vector<SomeIpIdentifier> CujCore023Service::getRequestedServices() const {
  SomeIpIdentifier cuj23PubSdvService;
  cuj23PubSdvService.serviceId = cuj23SdvPublicationServiceId;
  cuj23PubSdvService.instanceId = cuj23SdvInstanceId;
  cuj23PubSdvService.major = 1;
  cuj23PubSdvService.minor = 0;

  SomeIpIdentifier cuj23InterfaceSdvService;
  cuj23InterfaceSdvService.serviceId = cuj23SdvInterfaceServiceId;
  cuj23InterfaceSdvService.instanceId = cuj23SdvInstanceId;
  cuj23InterfaceSdvService.major = 1;
  cuj23InterfaceSdvService.minor = 0;
  return {cuj23PubSdvService, cuj23InterfaceSdvService};
}

EventMap CujCore023Service::getEvents() const {
  EventMap events = EventMap();
  events[CUJ_CORE_023_SERVICE_EVENT] = {CUJ_CORE_023_SERVICE_EVENTGROUP};
  return events;
}

void CujCore023Service::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                               std::shared_ptr<vsomeip::application> app) {
  mProduceThread =
      std::thread(&CujCore023Service::start_produce, this, runtime, app);
  mRequestThread =
      std::thread(&CujCore023Service::start_request, this, runtime, app);
}

void CujCore023Service::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  mTerminate = true;
  mProduceThread.join();
}

void CujCore023Service::start_produce(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  while (!mTerminate) {
    LOG_I("Publishing payload with value %d.", mCujEvent.getValue());
    auto payload_data = mCujEvent.serialize();
    auto payload = runtime->create_payload(payload_data);
    app->notify(getServiceId(), getInstanceId(), CUJ_CORE_023_SERVICE_EVENT,
                payload);
    mCujEvent.setValue(mCujEvent.getValue() + 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(PUBLISH_INTERVAL_MS));
  }
}

void CujCore023Service::start_request(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  uint32_t counter = 0;
  while (!mTerminate) {
    std::unique_lock lk(mRequestMutex);
    mRequestCv.wait(lk, [this] { return sdvInterfaceStarted; });
    lk.unlock();

    uint32_t request_val = mInitialRequestValue + counter;

    std::shared_ptr<vsomeip::message> request =
        runtime->create_request(/*use_tcp=*/true);
    request->set_service(cuj23SdvInterfaceServiceId);
    request->set_instance(cuj23SdvInstanceId);
    request->set_interface_version(1);
    request->set_method(kCuj23SdvMethod);

    std::vector<vsomeip::byte_t> message_payload;

    uint32_t network_value = htonl(request_val);
    uint8_t byte_data[4];
    memcpy(byte_data, &network_value, sizeof(network_value));

    for (int i = 0; i < 4; ++i) {
      message_payload.push_back(byte_data[i]);
    }

    std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
    payload->set_data(message_payload);
    request->set_payload(payload);

    LOG_I("Sending Request to Add Ten for value %d", request_val);
    app->send(request);
    counter++;
    std::this_thread::sleep_for(
        std::chrono::milliseconds(METHOD_CALL_INTERVAL_MS));
  }
}

/******************* Cuj23Event **************/

Cuj23Event::Cuj23Event(uint32_t value) { mData.value = value; }

std::vector<vsomeip::byte_t> Cuj23Event::serialize() const {
  std::vector<vsomeip::byte_t> serialized_data;
  uint32_t network_value = htonl(mData.value);
  uint8_t byte_data[4];
  memcpy(byte_data, &network_value, sizeof(network_value));

  for (int i = 0; i < 4; ++i) {
    serialized_data.push_back(byte_data[i]);
  }

  return serialized_data;
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase(
      {std::make_shared<CujCore023Service>(0, 300)}, CUJ_CORE_023_SERVICE_NAME);
  ecu.start();
  return 0;
}