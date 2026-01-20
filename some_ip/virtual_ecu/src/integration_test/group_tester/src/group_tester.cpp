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

#include "group_tester.h"

#include <netinet/in.h>

#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <thread>

namespace virtual_ecu {

GroupEventService::GroupEventService()
    : AbstractService(SomeIpIdentifier{.serviceId = GROUP_SERVICE_ID,
                                       .instanceId = GROUP_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}),
      mGroupEvent(true, 42), mTerminate(false) {}

GroupEventService::~GroupEventService() {}

EventMap GroupEventService::getEvents() const {
  EventMap events = EventMap();
  events[GROUP_SERVICE_EVENT] = {GROUP_SERVICE_EVENTGROUP};
  return events;
}

void GroupEventService::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                               std::shared_ptr<vsomeip::application> app) {
  mThread = std::thread(&GroupEventService::produce, this, runtime, app);
}

void GroupEventService::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  mTerminate = true;
  mThread.join();
}

void GroupEventService::produce(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app) {
  while (!mTerminate) {
    auto payload_data = mGroupEvent.serialize();
    auto payload = runtime->create_payload(payload_data);
    app->notify(getServiceId(), getInstanceId(), GROUP_SERVICE_EVENT, payload);
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
  }
}

/******************* CounterLoad **************/

GroupEvent::GroupEvent(bool sample_boolean, uint32_t sample_int) {
  SampleBoolean b;
  b.sample_boolean = sample_boolean;
  mData.first_field = b;
  SampleInt i;
  i.sample_int = sample_int;
  mData.second_field = i;
}

std::vector<vsomeip::byte_t> GroupEvent::serialize() const {
  uint8_t serialized_data[5];
  serialized_data[0] = mData.first_field.sample_boolean ? 1 : 0;
  uint32_t serialized_int = htonl(mData.second_field.sample_int);
  memcpy(&serialized_data[1], &serialized_int, sizeof(serialized_int));

  return std::vector<vsomeip::byte_t>(serialized_data, serialized_data + 5);
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase({std::make_shared<GroupEventService>()},
                                      GROUP_SERVICE_NAME);
  ecu.start();
  return 0;
}