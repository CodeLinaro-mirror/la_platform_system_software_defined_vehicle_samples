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

#ifndef TIRE_PRESSURE_H
#define TIRE_PRESSURE_H

#include <vsomeip_abstract_service.h>

#include <cstdint>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

class TirePressure {
public:
  TirePressure(uint32_t pressure);

  uint32_t getPressure() const { return pressure; }

  std::vector<vsomeip::byte_t> serialize(size_t lengthFieldSize) const;
  static std::tuple<TirePressure, bool>
  deserialize(vsomeip::byte_t *data, size_t length, size_t lengthFieldSize);

private:
  uint32_t pressure;
};

class CompositeTirePressure {
public:
  CompositeTirePressure(uint32_t outerPressure, uint32_t innerPressure);

  uint32_t getOuterPressure() const { return outerPressure; }

  uint32_t getInnerPressure() const { return innerPressure; }

  std::vector<vsomeip::byte_t> serialize(size_t outerLengthFieldSize,
                                         size_t innerLengthFieldSize) const;
  static std::tuple<CompositeTirePressure, bool>
  deserialize(vsomeip::byte_t *data, size_t length, size_t outerLengthFieldSize,
              size_t innerLengthFieldSize);

private:
  uint32_t outerPressure;
  uint32_t innerPressure;
};

class TirePressureService : public AbstractService {
public:
  TirePressureService();
  virtual ~TirePressureService();

  virtual void
  onVsomeipAvailabilityChange(std::shared_ptr<vsomeip::runtime> runtime,
                              std::shared_ptr<vsomeip::application> app,
                              vsomeip::service_t service,
                              vsomeip::instance_t instance, bool is_available);
  virtual void onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app,
                                const std::shared_ptr<vsomeip::message> &msg);
  virtual void onVsomeipRequest(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app,
                                const std::shared_ptr<vsomeip::message> &msg);

  virtual std::vector<vsomeip::method_t> getMethods() const;
  virtual EventMap getEvents() const;
  virtual std::vector<SomeIpIdentifier> getRequestedServices() const;

  virtual void onInit(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app);
  virtual void onStop(std::shared_ptr<vsomeip::application> app);

private:
  std::thread offer_tp_thread;
  std::thread offer_ctp_thread;
  bool stopOffer;

  uint32_t generateRandomPressure();
  void offer_tire_pressure_event(std::shared_ptr<vsomeip::runtime> runtime,
                                 std::shared_ptr<vsomeip::application> app);
  void offer_composite_tire_pressure_event(
      std::shared_ptr<vsomeip::runtime> runtime,
      std::shared_ptr<vsomeip::application> app);
};
} // namespace virtual_ecu

#endif
