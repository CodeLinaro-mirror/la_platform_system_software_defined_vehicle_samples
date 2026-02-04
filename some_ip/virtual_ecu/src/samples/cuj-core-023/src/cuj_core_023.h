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

#ifndef CUJ_CORE_023_H
#define CUJ_CORE_023_H

#include <vsomeip_abstract_service.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

struct Cuj23EventData {
  uint32_t value;
};

class Cuj23Event {
public:
  Cuj23Event(uint32_t value);
  std::vector<vsomeip::byte_t> serialize() const;

  uint32_t getValue() { return mData.value; }

  void setValue(uint32_t value) { mData.value = value; }

private:
  Cuj23EventData mData;
};

class CujCore023Service : public AbstractService {
public:
  CujCore023Service(uint32_t initial_value, uint32_t initial_request_value);
  virtual ~CujCore023Service();

  virtual void onVsomeipAvailabilityChange(
      std::shared_ptr<vsomeip::runtime>,
      std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
      vsomeip::instance_t instance, bool is_available) override;

  virtual void
  onVsomeipRequest(std::shared_ptr<vsomeip::runtime> runtime,
                   std::shared_ptr<vsomeip::application> app,
                   const std::shared_ptr<vsomeip::message> &request) override;

  virtual void
  onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                   std::shared_ptr<vsomeip::application> app,
                   const std::shared_ptr<vsomeip::message> &msg) override;

  virtual std::vector<vsomeip::method_t> getMethods() const override;

  virtual std::vector<SomeIpIdentifier> getRequestedServices() const override;

  virtual EventMap getEvents() const override;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);

  virtual void onStop(std::shared_ptr<vsomeip::application> app);

private:
  void start_produce(std::shared_ptr<vsomeip::runtime> runtime,
                     std::shared_ptr<vsomeip::application> app);
  void start_request(std::shared_ptr<vsomeip::runtime> runtime,
                     std::shared_ptr<vsomeip::application> app);
  Cuj23Event mCujEvent;
  uint32_t mInitialRequestValue;
  std::thread mProduceThread;
  std::thread mRequestThread;
  bool sdvInterfaceStarted;
  std::mutex mRequestMutex;
  std::condition_variable mRequestCv;
  bool mTerminate;
};
} // namespace virtual_ecu

#endif
