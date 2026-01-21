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
#include "vehicle_health_monitor.h"

#include "perfetto/tracing/tracing.h"
#include "perfetto/tracing/track_event.h"

#include <sdv/tracing_init.h>

#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <cstdint>

PERFETTO_DEFINE_CATEGORIES(perfetto::Category("sample"));
PERFETTO_TRACK_EVENT_STATIC_STORAGE();

constexpr vsomeip::service_t requestedServiceId = 0x4450;
constexpr vsomeip::event_t kSubscribeHealthReportEvent = 0x8450;
constexpr vsomeip::eventgroup_t kSubscribeHealthReportEventGroup = 0x9450;

namespace virtual_ecu {
VehicleHealthMonitorService::VehicleHealthMonitorService()
    : AbstractService(
          SomeIpIdentifier{.serviceId = VEHICLE_HEALTH_MONITOR_SERVICE_ID,
                           .instanceId = VEHICLE_HEALTH_MONITOR_INSTANCE_ID,
                           .major = 1,
                           .minor = 0}) {}

void VehicleHealthMonitorService::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>,
    std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
    vsomeip::instance_t instance, bool is_available) {
  if (service == requestedServiceId && is_available) {
    SomeIpIdentifier publishingService{.serviceId = requestedServiceId,
                                       .instanceId = instance,
                                       .major = 1,
                                       .minor = 0};
    subscribe(app, publishingService, kSubscribeHealthReportEventGroup,
              kSubscribeHealthReportEvent);
  }
}

void VehicleHealthMonitorService::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &msg) {
  auto methodId = msg->get_method();
  if (methodId == kSubscribeHealthReportEvent) {
    std::shared_ptr<vsomeip::payload> payload = msg->get_payload();
    auto res =
        HealthReport::deserialize(payload->get_data(), payload->get_length(),
                                  /*lengthFieldSize=*/0);
    if (std::get<1>(res)) {
      HealthReport report = std::get<0>(res);

      // Identify the instance the message came from
      vsomeip::instance_t instance = msg->get_instance();

      TRACE_EVENT_INSTANT("sample",
                          "HM_PERF_TEST, SOMEIP_SUB: Received health report");
      LOG_I("Received health report from instance%x. All monitored service "
            "bundles "
            "healthy? %s All service "
            "bundles alive? "
            "%s",
            instance, report.getAllMonitoredHealthy() ? "True" : "False",
            report.getOemServicesAlive() ? "True" : "False");
    } else {
      LOG_E("Error while deserializing health report!");
    }
  }
}

std::vector<SomeIpIdentifier>
VehicleHealthMonitorService::getRequestedServices() const {
  std::vector<SomeIpIdentifier> services;
  std::vector<vsomeip::instance_t> instances = {
      0x1, 0x2}; // Add all instances you want to listen to.
  for (vsomeip::instance_t instance : instances) {
    SomeIpIdentifier service;
    service.serviceId = requestedServiceId;
    service.instanceId = instance;
    service.major = 1;
    service.minor = 0;
    services.push_back(service);
  }
  return services;
}

/************ HealthReport *****/
HealthReport::HealthReport(bool all_healthy, bool services_alive)
    : all_monitored_service_bundles_healthy(all_healthy),
      all_service_bundles_alive(services_alive) {}

std::tuple<HealthReport, bool>
HealthReport::deserialize(vsomeip::byte_t *data, size_t length,
                          size_t lengthFieldSize) {
  if (length == 2 + lengthFieldSize) {
    bool all_healthy = data[lengthFieldSize];
    bool services_alive = data[lengthFieldSize + 1];
    return std::make_tuple(HealthReport(all_healthy, services_alive), true);
  } else {
    LOG_E("Wrong health report message size: %zu bytes, expected %zu\n", length,
          4 + lengthFieldSize);
    return std::make_tuple(HealthReport(false, false), false);
  }
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  android::sdv::InitPerfettoWithTrackEvents<perfetto::TrackEvent>();
  VirtualEcuBase ecu =
      VirtualEcuBase({std::make_shared<VehicleHealthMonitorService>()},
                     VEHICLE_HEALTH_MONITOR_SERVICE_NAME);
  ecu.start();
  return 0;
}
