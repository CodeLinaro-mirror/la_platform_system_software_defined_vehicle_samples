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

#include "tire_pressure_service.h"

#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <tuple>

constexpr vsomeip::service_t tirePressureServiceId = 0x0010;
constexpr vsomeip::instance_t tirePressureInstanceId = 0x0001;

constexpr vsomeip::service_t compositeTirePressureServiceId = 0x0012;
constexpr vsomeip::instance_t compositeTirePressureInstanceId = 0x0001;

constexpr vsomeip::method_t offeredMethodId = 5000;

constexpr vsomeip::event_t kSubscribeTirePressureEvent = 10;
constexpr vsomeip::eventgroup_t kSubscribeTirePressureEventGroup = 0x432;

constexpr vsomeip::event_t kSubscribeCompositeTirePressureEvent = 11;
constexpr vsomeip::eventgroup_t kSubscribeCompositeTirePressureEventGroup =
    0x433;

namespace virtual_ecu {

static uint32_t generateRandomPressure() { return 40 - (rand() % 30); }

TirePressureService::TirePressureService()
    : AbstractService(SomeIpIdentifier{.serviceId = TIRE_PRESSURE_SERVICE_ID,
                                       .instanceId = TIRE_PRESSURE_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}),
      stopOffer(false) {}

TirePressureService::~TirePressureService() {}

void TirePressureService::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>,
    std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
    vsomeip::instance_t instance, bool is_available) {
  if (service == tirePressureServiceId && instance == tirePressureInstanceId &&
      is_available) {
    SomeIpIdentifier publishingService{.serviceId = tirePressureServiceId,
                                       .instanceId = tirePressureInstanceId,
                                       .major = 1,
                                       .minor = 0};
    subscribe(app, publishingService, kSubscribeTirePressureEventGroup,
              kSubscribeTirePressureEvent);
  }

  if (service == compositeTirePressureServiceId &&
      instance == compositeTirePressureInstanceId && is_available) {
    SomeIpIdentifier publishingService{
        .serviceId = compositeTirePressureServiceId,
        .instanceId = compositeTirePressureInstanceId,
        .major = 1,
        .minor = 0};
    subscribe(app, publishingService, kSubscribeCompositeTirePressureEventGroup,
              kSubscribeCompositeTirePressureEvent);
  }
}

void TirePressureService::onVsomeipRequest(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &msg) {
  auto methodId = msg->get_method();

  if (methodId == offeredMethodId) {
    auto payload = msg->get_payload();
    auto tp = TirePressure::deserialize(payload->get_data(),
                                        payload->get_length(), 2);
    if (std::get<1>(tp)) {
      LOG_I("[FIRE AND FORGET SUBSCRIBER] [TirePressure::FRONT_LEFT] Received "
            "tire pressure "
            "value %u",
            std::get<0>(tp).getPressure());
    }
  }
}

void TirePressureService::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &msg) {
  auto methodId = msg->get_method();
  auto payload = msg->get_payload();
  LOG_I("TirePressureService::onVsomeipMessage(): method=%x, %i bytes",
        methodId, payload->get_length());

  if (methodId == kSubscribeTirePressureEvent) {
    auto tp = TirePressure::deserialize(payload->get_data(),
                                        payload->get_length(), 2);
    if (std::get<1>(tp)) {
      LOG_I("[EVENT SUBSCRIBER] [SomeIpTirePressure::REAR_LEFT] Received tire "
            "pressure "
            "value %u",
            std::get<0>(tp).getPressure());
    }
  } else if (methodId == kSubscribeCompositeTirePressureEvent) {
    auto ctp = CompositeTirePressure::deserialize(payload->get_data(),
                                                  payload->get_length(), 0, 0);
    if (std::get<1>(ctp)) {
      LOG_I("[EVENT SUBSCRIBER] [SomeIpCompositePressure::REAR_LEFT] Received "
            "composite "
            "tire "
            "pressure value. Outer pressure = %u, Inner Pressure = %u.",
            std::get<0>(ctp).getOuterPressure(),
            std::get<0>(ctp).getInnerPressure());
    }
  } else {
    LOG_I("Received unknown message with ID %d", methodId);
  }
}

std::vector<vsomeip::method_t> TirePressureService::getMethods() const {
  return {offeredMethodId};
}

EventMap TirePressureService::getEvents() const {
  EventMap events = EventMap();
  const std::set<vsomeip::eventgroup_t> tp_eventgroup = {
      TIRE_PRESSURE_EVENTGROUP};
  const std::set<vsomeip::eventgroup_t> composite_tp_eventgroup = {
      TIRE_PRESSURE_COMPOSITE_EVENTGROUP};

  events[TIRE_PRESSURE_EVENT] = tp_eventgroup;
  events[TIRE_PRESSURE_COMPOSITE_EVENT] = composite_tp_eventgroup;

  return events;
}

std::vector<SomeIpIdentifier>
TirePressureService::getRequestedServices() const {
  SomeIpIdentifier tirePressureService;
  tirePressureService.serviceId = tirePressureServiceId;
  tirePressureService.instanceId = tirePressureInstanceId;
  tirePressureService.major = 1;
  tirePressureService.minor = 0;

  SomeIpIdentifier compositeTirePressureService;
  compositeTirePressureService.serviceId = compositeTirePressureServiceId;
  compositeTirePressureService.instanceId = compositeTirePressureInstanceId;
  compositeTirePressureService.major = 1;
  compositeTirePressureService.minor = 0;
  return {tirePressureService, compositeTirePressureService};
}

void TirePressureService::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  stopOffer = true;
  offer_tp_thread.join();
  offer_ctp_thread.join();
}

void TirePressureService::offer_tire_pressure_event(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
  // set size of struct in bytes (size field is 2 bytes)
  while (!stopOffer) {
    TirePressure tirePressure =
        TirePressure(virtual_ecu::generateRandomPressure());
    auto tp_bytes = tirePressure.serialize(2);
    payload->set_data(tp_bytes);
    LOG_I("[EVENT PUBLISHER] [SomeIpPressure::REAR_RIGHT] Notifying "
          "subscribers of new tire "
          "pressure value %u",
          tirePressure.getPressure());
    app->notify(TIRE_PRESSURE_SERVICE_ID, TIRE_PRESSURE_INSTANCE_ID,
                TIRE_PRESSURE_EVENT, payload);
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
  }
}

void TirePressureService::offer_composite_tire_pressure_event(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
  // set size of struct in bytes (size field is 2 bytes)
  while (!stopOffer) {
    CompositeTirePressure cTirePressure =
        CompositeTirePressure(virtual_ecu::generateRandomPressure(),
                              virtual_ecu::generateRandomPressure());
    auto ctp_bytes = cTirePressure.serialize(0, 0);
    payload->set_data(ctp_bytes);
    LOG_I("[EVENT PUBLISHER] [SomeIpCompositePressure::REAR_RIGHT] Notifying "
          "subscribers of "
          "new composite tire pressure value. Outer = %u, Inner = "
          "%u",
          cTirePressure.getOuterPressure(), cTirePressure.getInnerPressure());
    app->notify(TIRE_PRESSURE_SERVICE_ID, TIRE_PRESSURE_INSTANCE_ID,
                TIRE_PRESSURE_COMPOSITE_EVENT, payload);
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
  }
}

void TirePressureService::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                                 std::shared_ptr<vsomeip::application> app) {
  offer_tp_thread = std::thread(&TirePressureService::offer_tire_pressure_event,
                                this, runtime, app);
  offer_ctp_thread =
      std::thread(&TirePressureService::offer_composite_tire_pressure_event,
                  this, runtime, app);
}

/************ TirePressure *****/

std::vector<vsomeip::byte_t> serializeTirePressure(size_t lengthFieldSize,
                                                   size_t struct_size_in_bytes,
                                                   uint32_t pressure) {
  std::vector<vsomeip::byte_t> data;
  if (lengthFieldSize > 0) {
    for (int i = 0; i < lengthFieldSize - 1; ++i) {
      data.push_back(0);
    }
    data.push_back(struct_size_in_bytes);
  }

  for (int i = 3; i >= 0; --i) {
    vsomeip::byte_t byte_data = pressure >> (8 * i);
    data.push_back(byte_data);
  }
  return data;
}

TirePressure::TirePressure(uint32_t pressure) { this->pressure = pressure; }

std::tuple<TirePressure, bool>
TirePressure::deserialize(vsomeip::byte_t *data, size_t length,
                          size_t lengthFieldSize) {
  if (length == 4 + lengthFieldSize) {
    uint32_t pressure = 0;
    for (int i = 0; i < 4; ++i) {
      pressure += data[lengthFieldSize + i] << (8 * (3 - i));
    }
    return std::make_tuple(TirePressure(pressure), true);
  } else {
    LOG_E("Wrong tire pressure message size: %zu bytes, expected %zu\n", length,
          4 + lengthFieldSize);
    return std::make_tuple(TirePressure(0), false);
  }
}

std::vector<vsomeip::byte_t>
TirePressure::serialize(size_t lengthFieldSize) const {
  return serializeTirePressure(lengthFieldSize, 4, pressure);
}

CompositeTirePressure::CompositeTirePressure(uint32_t outerPressure,
                                             uint32_t innerPressure) {
  this->outerPressure = outerPressure;
  this->innerPressure = innerPressure;
}

std::tuple<CompositeTirePressure, bool>
CompositeTirePressure::deserialize(vsomeip::byte_t *data, size_t length,
                                   size_t outerLengthFieldSize,
                                   size_t innerLengthFieldSize) {
  if (length == 8 + outerLengthFieldSize + innerLengthFieldSize) {
    uint32_t outerPressure = 0;
    for (int i = 0; i < 4; ++i) {
      outerPressure += data[outerLengthFieldSize + i] << (8 * (3 - i));
    }

    uint32_t innerPressure = 0;
    for (int i = 0; i < 4; ++i) {
      innerPressure += data[outerLengthFieldSize + 4 + innerLengthFieldSize + i]
                       << (8 * (3 - i));
    }
    return std::make_tuple(CompositeTirePressure(outerPressure, innerPressure),
                           true);
  } else {
    LOG_E("Wrong tire pressure message size: %zu bytes, expected %zu\n", length,
          outerLengthFieldSize + innerLengthFieldSize + 8);
    return std::make_tuple(CompositeTirePressure(0, 0), false);
  }
}

std::vector<vsomeip::byte_t>
CompositeTirePressure::serialize(size_t outerLengthFieldSize,
                                 size_t innerLengthFieldSize) const {
  std::vector<vsomeip::byte_t> data = serializeTirePressure(
      outerLengthFieldSize, 8 + innerLengthFieldSize, outerPressure);
  std::vector<vsomeip::byte_t> innerTpData =
      serializeTirePressure(innerLengthFieldSize, 4, innerPressure);

  data.insert(data.end(), innerTpData.begin(), innerTpData.end());
  return data;
}

} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase({std::make_shared<TirePressureService>()},
                                      TIRE_PRESSURE_SERVICE_NAME);
  ecu.start();
  return 0;
}
