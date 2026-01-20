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

#ifndef VEHICLE_DATA_H
#define VEHICLE_DATA_H

#include <vsomeip_abstract_service.h>

#include <cstdint>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

class VehicleDataService : public AbstractService {
public:
  struct VehicleData {
    float speed;
    uint8_t gear;
  };

  VehicleDataService();
  virtual ~VehicleDataService();

  virtual EventMap getEvents() const;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);
  virtual void onStop(std::shared_ptr<vsomeip::application> app);

protected:
  bool stopOffer;
  virtual void offer_events(std::shared_ptr<vsomeip::runtime> runtime,
                            std::shared_ptr<vsomeip::application> app) = 0;
  void sendVehicleData(std::shared_ptr<vsomeip::runtime> runtime,
                       std::shared_ptr<vsomeip::application> app,
                       VehicleData &vehicle_data);

private:
  std::thread offer_thread;
};

class SimulatedVehicleDataService : public VehicleDataService {
protected:
  virtual void offer_events(std::shared_ptr<vsomeip::runtime> runtime,
                            std::shared_ptr<vsomeip::application> app);
};

class ExternalVehicleDataService : public VehicleDataService {
public:
  ExternalVehicleDataService(int port);

protected:
  virtual void offer_events(std::shared_ptr<vsomeip::runtime> runtime,
                            std::shared_ptr<vsomeip::application> app);

private:
  int port;

  int createServer(int *result_server_socket);
  void handleClient(int client_socket,
                    std::shared_ptr<vsomeip::runtime> runtime,
                    std::shared_ptr<vsomeip::application> app);
};

} // namespace virtual_ecu
#endif
