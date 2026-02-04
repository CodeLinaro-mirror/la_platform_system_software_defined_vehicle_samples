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

#include <vsomeip_abstract_service.h>
#include <vsomeip_log.h>

#include <chrono>
#include <thread>
#include <vector>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

AbstractService::AbstractService(SomeIpIdentifier identifier)
    : mIdentifier(identifier) {}
AbstractService::~AbstractService() {}

void AbstractService::subscribe(std::shared_ptr<vsomeip::application> app,
                                SomeIpIdentifier service,
                                vsomeip::eventgroup_t eventgroup,
                                vsomeip::event_t event) {
  app->request_event(service.serviceId, service.instanceId, event, {eventgroup},
                     vsomeip::event_type_e::ET_EVENT,
                     vsomeip::reliability_type_e::RT_RELIABLE);
  app->subscribe(service.serviceId, service.instanceId, eventgroup,
                 service.major, event);
  mSubscribedEventGroups.push_back({service, eventgroup});
}

void AbstractService::unsubscribe(std::shared_ptr<vsomeip::application> app,
                                  SomeIpIdentifier service,
                                  vsomeip::eventgroup_t eventgroup) {
  app->unsubscribe(service.serviceId, service.instanceId, eventgroup);
}

void AbstractService::onStop(std::shared_ptr<vsomeip::application> app) {
  for (auto eventgroup : mSubscribedEventGroups) {
    app->unsubscribe(std::get<0>(eventgroup).serviceId,
                     std::get<0>(eventgroup).instanceId,
                     std::get<1>(eventgroup));
  }
}

void AbstractService::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    vsomeip::service_t, vsomeip::instance_t, bool) {}

void AbstractService::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &) {}

void AbstractService::onVsomeipRequest(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &) {}

std::vector<vsomeip::method_t> AbstractService::getMethods() const {
  return {};
}

EventMap AbstractService::getEvents() const { return {}; }

std::vector<SomeIpIdentifier> AbstractService::getRequestedServices() const {
  return {};
}

void AbstractService::onInit(std::shared_ptr<vsomeip::runtime>,
                             std::shared_ptr<vsomeip::application>) {}

} // namespace virtual_ecu