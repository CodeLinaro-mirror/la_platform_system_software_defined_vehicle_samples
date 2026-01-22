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

#ifndef COUNTER_TESTER_H
#define COUNTER_TESTER_H

#include <vsomeip_abstract_service.h>

#include <condition_variable>
#include <mutex>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

struct __attribute__((packed)) CounterLoadData {
  uint8_t interval;
  uint32_t counter;
};

class CounterLoad {
public:
  CounterLoad(uint8_t interval = 0, uint32_t counter = 0);
  CounterLoad(const std::shared_ptr<vsomeip::payload> &payload);
  std::vector<vsomeip::byte_t> serialize() const;

  uint8_t getInterval() const { return mData.interval; }
  uint32_t getCounter() const { return mData.counter; }

  bool tick();

private:
  CounterLoadData mData;
};

class CounterService : public AbstractService {
public:
  CounterService();
  virtual ~CounterService();

  virtual void
  onVsomeipAvailabilityChange(std::shared_ptr<vsomeip::runtime> runtime,
                              std::shared_ptr<vsomeip::application> app,
                              vsomeip::service_t service,
                              vsomeip::instance_t instance, bool is_available);
  virtual void onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app,
                                const std::shared_ptr<vsomeip::message> &msg);
  virtual void
  onVsomeipRequest(std::shared_ptr<vsomeip::runtime> runtime,
                   std::shared_ptr<vsomeip::application> app,
                   const std::shared_ptr<vsomeip::message> &request);

  virtual std::vector<vsomeip::method_t> getMethods() const;
  virtual EventMap getEvents() const;
  virtual std::vector<SomeIpIdentifier> getRequestedServices() const;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);
  virtual void onStop(std::shared_ptr<vsomeip::application> app);

private:
  CounterLoad mCounter;
  std::mutex mCounterMutex;
  std::mutex mRunningMutex;
  std::condition_variable mRunning;
  std::thread mThread;
  bool mStop;
  bool mTerminate;

  void loadCounter(CounterLoad &load);
  void tick(std::shared_ptr<vsomeip::runtime> runtime,
            std::shared_ptr<vsomeip::application> app);
};
} // namespace virtual_ecu

#endif
