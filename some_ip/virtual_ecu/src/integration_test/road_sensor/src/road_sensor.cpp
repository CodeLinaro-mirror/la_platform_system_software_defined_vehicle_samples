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

#include "road_sensor.h"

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

RoadSensorData create_road_sensor_data() {
  RoadSensorData data;
  data.num_vehicles = 2;

  VehicleData first_vehicle;
  first_vehicle.velocity = 10.0f;
  first_vehicle.acceleration = 4.2f;
  first_vehicle.lane = 2;

  VehicleData second_vehicle;
  second_vehicle.velocity = 20.0f;
  second_vehicle.acceleration = 5.6f;
  second_vehicle.lane = 1;

  data.vehicle_data.push_back(first_vehicle);
  data.vehicle_data.push_back(second_vehicle);
  return data;
}
std::vector<vsomeip::byte_t> serialize(RoadSensorData data) {
  uint16_t vehicle_data_size = data.vehicle_data.size() * (4 + 4 + 1);
  size_t serialized_data_len = 1 + 2 + vehicle_data_size;
  uint8_t serialized_data[serialized_data_len];

  serialized_data[0] = data.num_vehicles;

  vehicle_data_size = htons(vehicle_data_size);
  memcpy(&serialized_data[1], &vehicle_data_size, sizeof(vehicle_data_size));
  size_t array_index = 3;

  for (int i = 0; i < data.vehicle_data.size(); ++i) {
    uint32_t serialized_velocity = htonl(
        *reinterpret_cast<uint32_t const *>(&data.vehicle_data[i].velocity));

    memcpy(&serialized_data[array_index], &serialized_velocity,
           sizeof(serialized_velocity));
    uint32_t serialized_acceleration =
        htonl(*reinterpret_cast<uint32_t const *>(
            &data.vehicle_data[i].acceleration));

    memcpy(&serialized_data[array_index + 4], &serialized_acceleration,
           sizeof(serialized_acceleration));
    serialized_data[array_index + 8] = data.vehicle_data[i].lane;
    array_index += 9;
  }
  return std::vector<vsomeip::byte_t>(serialized_data, serialized_data + 1 + 2 +
                                                           serialized_data_len);
}

RoadSensorService::RoadSensorService()
    : AbstractService(SomeIpIdentifier{.serviceId = ROAD_SENSOR_SERVICE_ID,
                                       .instanceId = ROAD_SENSOR_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}),
      mTerminate(false), mData(create_road_sensor_data()) {}

RoadSensorService::~RoadSensorService() {}

EventMap RoadSensorService::getEvents() const {
  EventMap events = EventMap();
  const std::set<vsomeip::eventgroup_t> object_sensor_eventgroup = {
      ROAD_SENSOR_SERVICE_EVENTGROUP};
  events[ROAD_SENSOR_SERVICE_EVENT] = object_sensor_eventgroup;
  return events;
}

void RoadSensorService::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                               std::shared_ptr<vsomeip::application> app) {
  mThread = std::thread(&RoadSensorService::produce, this, runtime, app);
}

void RoadSensorService::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  mTerminate = true;
  mThread.join();
}

void RoadSensorService::produce(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app) {
  while (!mTerminate) {
    auto payload_data = serialize(mData);
    auto payload = runtime->create_payload(payload_data);
    app->notify(getServiceId(), getInstanceId(), ROAD_SENSOR_SERVICE_EVENT,
                payload);
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
  }
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase({std::make_shared<RoadSensorService>()},
                                      ROAD_SENSOR_SERVICE_NAME);
  ecu.start();
  return 0;
}
