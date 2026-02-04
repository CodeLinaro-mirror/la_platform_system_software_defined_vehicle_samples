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
#ifndef HEALTH_MONITOR_SAMPLE_H
#define HEALTH_MONITOR_SAMPLE_H

#include <vsomeip_abstract_service.h>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {
class HealthReport {
public:
  bool getAllMonitoredHealthy() const {
    return all_monitored_service_bundles_healthy;
  }
  bool getOemServicesAlive() const { return all_service_bundles_alive; }
  static std::tuple<HealthReport, bool>
  deserialize(vsomeip::byte_t *data, size_t length, size_t lengthFieldSize);

private:
  HealthReport(bool all_monitored_service_bundles_healthy,
               bool all_service_bundles_alive);
  // Describes if monitored services are healthy and reported heartbeats on
  // time.
  bool all_monitored_service_bundles_healthy;
  // Describes if all service bundles are alive.
  bool all_service_bundles_alive;
};

class VehicleHealthMonitorService : public AbstractService {
public:
  VehicleHealthMonitorService();
  void onVsomeipAvailabilityChange(std::shared_ptr<vsomeip::runtime> runtime,
                                   std::shared_ptr<vsomeip::application> app,
                                   vsomeip::service_t service,
                                   vsomeip::instance_t instance,
                                   bool is_available) override;
  void onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                        std::shared_ptr<vsomeip::application> app,
                        const std::shared_ptr<vsomeip::message> &msg) override;
  std::vector<SomeIpIdentifier> getRequestedServices() const override;
};
} // namespace virtual_ecu
#endif
