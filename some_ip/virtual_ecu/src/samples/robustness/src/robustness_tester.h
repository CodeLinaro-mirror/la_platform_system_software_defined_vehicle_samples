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

#ifndef ROBUSTNESS_H
#define ROBUSTNESS_H

#include <vsomeip_abstract_service.h>

#include <cstdint>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

class RobustnessTesterService : public AbstractService {
public:
  RobustnessTesterService(bool);
  virtual ~RobustnessTesterService();

  virtual void onVsomeipAvailabilityChange(
      std::shared_ptr<vsomeip::runtime>,
      std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
      vsomeip::instance_t instance, bool is_available) override;

  virtual void
  onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                   std::shared_ptr<vsomeip::application> app,
                   const std::shared_ptr<vsomeip::message> &msg) override;

  virtual EventMap getEvents() const;

  virtual std::vector<SomeIpIdentifier> getRequestedServices() const override;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);
  virtual void onStop(std::shared_ptr<vsomeip::application> app);

private:
  std::thread mPublishThread;
  std::thread mClientThread;

  uint32_t request_value;
  bool sdvInterfaceStarted;
  std::mutex mRequestMutex;
  std::condition_variable mRequestCv;

  bool mStop;
  bool publisherMode;
  bool testPassed;
  uint32_t toggle_counter;
  void publish_event(std::shared_ptr<vsomeip::runtime> runtime,
                     std::shared_ptr<vsomeip::application> app);

  void request_service(std::shared_ptr<vsomeip::runtime> runtime,
                       std::shared_ptr<vsomeip::application> app);

  std::shared_ptr<vsomeip::message>
  create_rpc_request(std::shared_ptr<vsomeip::runtime> runtime);

  void fill_payload(std::shared_ptr<vsomeip::runtime> runtime,
                    std::shared_ptr<vsomeip::message> request, uint32_t value);
};
} // namespace virtual_ecu

#endif