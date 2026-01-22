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
#include <cstdint>
#include <mutex>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

struct __attribute__((packed)) SampleBoolean {
  bool sample_boolean;
};

struct __attribute__((packed)) SampleInt {
  uint32_t sample_int;
};

struct GroupEventData {
  SampleBoolean first_field;
  SampleInt second_field;
};

class GroupEvent {
public:
  GroupEvent(bool sample_boolean = false, uint32_t sample_int = 0);
  std::vector<vsomeip::byte_t> serialize() const;

  bool getInterval() const { return mData.first_field.sample_boolean; }
  uint32_t getCounter() const { return mData.second_field.sample_int; }

private:
  GroupEventData mData;
};

class GroupEventService : public AbstractService {
public:
  GroupEventService();
  virtual ~GroupEventService();

  virtual EventMap getEvents() const;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);

  virtual void onStop(std::shared_ptr<vsomeip::application> app);

private:
  void produce(std::shared_ptr<vsomeip::runtime> runtime,
               std::shared_ptr<vsomeip::application> app);

  GroupEvent mGroupEvent;
  std::thread mThread;
  bool mTerminate;
};
} // namespace virtual_ecu

#endif
