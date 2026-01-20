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

#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <functional>
#include <memory>
#include <unordered_set>
#include <utility>
#include <vector>

#include <vsomeip/vsomeip.hpp>

#define LOG_TAG "virtual_ecu"

namespace virtual_ecu {

VirtualEcuBase::VirtualEcuBase(
    std::vector<std::shared_ptr<AbstractService>> services,
    const std::string &name)
    : mRuntime(vsomeip::runtime::get()),
      mApp(mRuntime->create_application(name)) {
  for (auto offeredService : services) {
    mOfferedServices.push_back(offeredService);
  }
  mApp->init();

  registerServices();

  mApp->register_state_handler(std::bind(&VirtualEcuBase::onVsomeipStateChange,
                                         this, std::placeholders::_1));
}

VirtualEcuBase::~VirtualEcuBase() {}

void VirtualEcuBase::start() { mApp->start(); }

void VirtualEcuBase::stop() {
  for (auto service : mOfferedServices) {
    service->onStop(mApp);
  }
  mApp->clear_all_handler();

  for (auto service : mRequestedServices) {
    mApp->release_service(service.first.serviceId, service.first.instanceId);
  }

  mApp->stop();
}

void VirtualEcuBase::onVsomeipStateChange(vsomeip::state_type_e state) {
  LOG_I("vsomeip state changed -> %hhu", state);
  if (state == vsomeip::state_type_e::ST_REGISTERED) {
    for (auto &service : mOfferedServices) {
      LOG_I("Offering service 0x%x.0x%x", service->getServiceId(),
            service->getInstanceId());
      mApp->offer_service(service->getServiceId(), service->getInstanceId(),
                          service->getMajorVersion(),
                          service->getMinorVersion());
      for (const auto &i : service->getEvents()) {
        LOG_I("Offering event id %i", i.first);
        mApp->offer_event(service->getServiceId(), service->getInstanceId(),
                          /*event_id=*/i.first,
                          /*eventgroups=*/i.second);
      }
    }
    for (auto service : mRequestedServices) {
      LOG_I("Requesting service 0x%x.0x%x", service.first.serviceId,
            service.first.instanceId);
      mApp->request_service(service.first.serviceId, service.first.instanceId);
    }

    for (auto &service : mOfferedServices) {
      service->onInit(mRuntime, mApp);
    }
  }
}

void VirtualEcuBase::registerServices() {
  for (auto &service : mOfferedServices) {
    for (auto method : service->getMethods()) {
      LOG_I("Binding method 0x%x to service 0x%x.0x%x", method,
            service->getServiceId(), service->getInstanceId());
      mApp->register_message_handler(
          service->getServiceId(), service->getInstanceId(), method,
          std::bind(&AbstractService::onVsomeipRequest, service.get(), mRuntime,
                    mApp, std::placeholders::_1));
    }
    for (auto &requestedService : service->getRequestedServices()) {
      if (mRequestedServices.find(requestedService) ==
          mRequestedServices.end()) {
        mRequestedServices[requestedService] = {};
      }
      mRequestedServices[requestedService].push_back(service);
    }
  }
  for (auto &service : mRequestedServices) {
    mApp->register_availability_handler(
        service.first.serviceId, service.first.instanceId,
        [&](vsomeip::service_t serviceId, vsomeip::instance_t instance,
            bool available) {
          for (auto &requestingService : service.second) {
            requestingService->onVsomeipAvailabilityChange(
                mRuntime, mApp, serviceId, instance, available);
          }
        });

    mApp->register_message_handler(
        service.first.serviceId, service.first.instanceId, vsomeip::ANY_METHOD,
        [&](const std::shared_ptr<vsomeip::message> &msg) {
          for (auto &requestingService : service.second) {
            requestingService->onVsomeipMessage(mRuntime, mApp, msg);
          }
        });
  }
}
} // namespace virtual_ecu
