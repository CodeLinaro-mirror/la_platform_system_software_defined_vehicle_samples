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

#ifndef ROAD_SENSOR_H
#define ROAD_SENSOR_H

#include <vsomeip_abstract_service.h>

#include <cstdint>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

struct VehicleData {
  float velocity;
  float acceleration;
  uint8_t lane;
};

struct RoadSensorData {
  uint8_t num_vehicles;
  std::vector<VehicleData> vehicle_data;
};

class RoadSensorService : public AbstractService {
public:
  RoadSensorService();
  virtual ~RoadSensorService();
  virtual EventMap getEvents() const override;
  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);
  virtual void onStop(std::shared_ptr<vsomeip::application> app);

private:
  void produce(std::shared_ptr<vsomeip::runtime> runtime,
               std::shared_ptr<vsomeip::application> app);

  std::thread mThread;
  bool mTerminate;
  RoadSensorData mData;
};
} // namespace virtual_ecu
#endif
