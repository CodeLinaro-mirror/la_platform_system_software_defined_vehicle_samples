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

#include "object_sensor.h"

#include <netinet/in.h>

#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <tuple>

namespace virtual_ecu {

ObjectSensorData create_object_sensor_data() {
  ObjectSensorData data;
  data.object_type = 10;
  data.distance = 0;
  data.velocity = 4.2f;
  data.acceleration = 1.0f;
  data.relative = true;
  return data;
}

std::vector<vsomeip::byte_t> serialize(ObjectSensorData data) {
  uint8_t serialized_data[14];
  serialized_data[0] = data.object_type;
  uint32_t serialized_distance = htonl(data.distance);
  memcpy(&serialized_data[1], &serialized_distance,
         sizeof(serialized_distance));

  uint32_t serialized_velocity =
      htonl(*reinterpret_cast<uint32_t const *>(&data.velocity));
  memcpy(&serialized_data[5], &serialized_velocity,
         sizeof(serialized_velocity));

  uint32_t serialized_acceleration =
      htonl(*reinterpret_cast<uint32_t const *>(&data.acceleration));
  memcpy(&serialized_data[9], &serialized_acceleration,
         sizeof(serialized_acceleration));

  serialized_data[13] = data.relative ? 1 : 0;

  return std::vector<vsomeip::byte_t>(serialized_data, serialized_data + 14);
}

ObjectSensorService::ObjectSensorService()
    : AbstractService(SomeIpIdentifier{.serviceId = OBJECT_SENSOR_SERVICE_ID,
                                       .instanceId = OBJECT_SENSOR_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}),
      mTerminate(false), mData(create_object_sensor_data()) {}

ObjectSensorService::~ObjectSensorService() {}

EventMap ObjectSensorService::getEvents() const {
  EventMap events = EventMap();
  const std::set<vsomeip::eventgroup_t> object_sensor_eventgroup = {
      OBJECT_SENSOR_SERVICE_EVENTGROUP};

  events[OBJECT_SENSOR_SERVICE_EVENT] = object_sensor_eventgroup;

  return events;
}

void ObjectSensorService::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                                 std::shared_ptr<vsomeip::application> app) {
  mThread = std::thread(&ObjectSensorService::produce, this, runtime, app);
}

void ObjectSensorService::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  mTerminate = true;
  mThread.join();
}

void ObjectSensorService::produce(std::shared_ptr<vsomeip::runtime> runtime,
                                  std::shared_ptr<vsomeip::application> app) {
  while (!mTerminate) {
    auto payload_data = serialize(mData);
    auto payload = runtime->create_payload(payload_data);
    app->notify(getServiceId(), getInstanceId(), OBJECT_SENSOR_SERVICE_EVENT,
                payload);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }
}

} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase({std::make_shared<ObjectSensorService>()},
                                      OBJECT_SENSOR_SERVICE_NAME);
  ecu.start();
  return 0;
}
