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

#ifndef SDV_HELLO_TESTER_H
#define SDV_HELLO_TESTER_H

#include <vsomeip_abstract_service.h>

#include <condition_variable>
#include <memory>
#include <mutex>

namespace virtual_ecu {

class SdvHelloTester : public AbstractService {
public:
  SdvHelloTester(std::string name, std::shared_ptr<std::mutex> mutex,
                 std::shared_ptr<std::condition_variable> conditionVariable);
  virtual ~SdvHelloTester();

  std::string getLastReceived();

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
  std::string mName;
  std::shared_ptr<std::mutex> mMutex;
  std::shared_ptr<std::condition_variable> mConditionVariable;
  std::string mLastReceived;

  void send_hello(std::shared_ptr<vsomeip::runtime> runtime,
                  std::shared_ptr<vsomeip::application> app);
};
} // namespace virtual_ecu

#endif
