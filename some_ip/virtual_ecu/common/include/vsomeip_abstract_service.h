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

#ifndef ABSTRACT_SERVICE_H
#define ABSTRACT_SERVICE_H

#include <unordered_map>
#include <vector>

#include <vsomeip/vsomeip.hpp>

typedef std::unordered_map<vsomeip::event_t, std::set<vsomeip::eventgroup_t>>
    EventMap;

struct SomeIpIdentifier {
  vsomeip::service_t serviceId;
  vsomeip::instance_t instanceId;
  vsomeip::major_version_t major;
  vsomeip::minor_version_t minor;
  bool operator==(const SomeIpIdentifier &other) const {
    return serviceId == other.serviceId && instanceId == other.instanceId &&
           major == other.major && minor == other.minor;
  }
};

struct SomeIpIdentifierHash {
  size_t operator()(SomeIpIdentifier service) const noexcept {
    size_t hash_value = 17;
    hash_value *= 31;
    hash_value += std::hash<uint16_t>()(service.serviceId);
    hash_value *= 31;
    hash_value += std::hash<uint16_t>()(service.instanceId);
    hash_value *= 31;
    hash_value += std::hash<uint8_t>()(service.major);
    hash_value *= 31;
    hash_value += std::hash<uint32_t>()(service.minor);
    return hash_value;
  }
};

namespace virtual_ecu {

class AbstractService {
public:
  AbstractService(SomeIpIdentifier identifier);
  virtual ~AbstractService();
  vsomeip::service_t getServiceId() const { return mIdentifier.serviceId; }
  vsomeip::instance_t getInstanceId() const { return mIdentifier.instanceId; }
  vsomeip::major_version_t getMajorVersion() const { return mIdentifier.major; }
  vsomeip::minor_version_t getMinorVersion() const { return mIdentifier.minor; }

  virtual void
  onVsomeipAvailabilityChange(std::shared_ptr<vsomeip::runtime> runtime,
                              std::shared_ptr<vsomeip::application> app,
                              vsomeip::service_t service,
                              vsomeip::instance_t instance, bool is_available);

  virtual void onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app,
                                const std::shared_ptr<vsomeip::message> &msg);

  virtual void onVsomeipRequest(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app,
                                const std::shared_ptr<vsomeip::message> &msg);

  virtual std::vector<vsomeip::method_t> getMethods() const;
  virtual EventMap getEvents() const;
  virtual std::vector<SomeIpIdentifier> getRequestedServices() const;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);

  virtual void onStop(std::shared_ptr<vsomeip::application> app);

  virtual void subscribe(std::shared_ptr<vsomeip::application> app,
                         SomeIpIdentifier service,
                         vsomeip::eventgroup_t eventgroup,
                         vsomeip::event_t = vsomeip::ANY_EVENT);

  virtual void unsubscribe(std::shared_ptr<vsomeip::application> app,
                           SomeIpIdentifier service,
                           vsomeip::eventgroup_t eventgroup);

private:
  SomeIpIdentifier mIdentifier;
  std::vector<std::tuple<SomeIpIdentifier, vsomeip::eventgroup_t>>
      mSubscribedEventGroups;
};
} // namespace virtual_ecu
#endif
