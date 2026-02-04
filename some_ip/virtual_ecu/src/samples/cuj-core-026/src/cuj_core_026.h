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

#ifndef CUJ_CORE_026_H
#define CUJ_CORE_026_H

#include <vsomeip_abstract_service.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

struct Cuj26EventData {
  std::string value;
  std::vector<uint8_t> load;
};

class Cuj26Event {
public:
  Cuj26Event(std::string value, std::vector<uint8_t> load);
  std::vector<vsomeip::byte_t> serialize() const;

  std::string &getValue() { return mData.value; }
  std::vector<uint8_t> &getLoad() { return mData.load; }

private:
  Cuj26EventData mData;
};

class CujCore026Service : public AbstractService {
public:
  CujCore026Service(std::string value, std::vector<uint8_t> load,
                    uint32_t pub_interval, uint32_t pub_count);
  virtual ~CujCore026Service();

  virtual void
  onVsomeipAvailabilityChange(std::shared_ptr<vsomeip::runtime>,
                              std::shared_ptr<vsomeip::application> app,
                              vsomeip::service_t service,
                              vsomeip::instance_t instance, bool is_available);

  virtual void onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app,
                                const std::shared_ptr<vsomeip::message> &msg);

  virtual std::vector<SomeIpIdentifier> getRequestedServices() const;

  virtual EventMap getEvents() const;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);

  virtual void onStop(std::shared_ptr<vsomeip::application> app);

private:
  void produce(std::shared_ptr<vsomeip::runtime> runtime,
               std::shared_ptr<vsomeip::application> app);

  Cuj26Event mCujEvent;
  uint32_t pub_interval;
  uint32_t pub_count;
  std::thread mThread;
  bool mTerminate;
};
} // namespace virtual_ecu

#endif
