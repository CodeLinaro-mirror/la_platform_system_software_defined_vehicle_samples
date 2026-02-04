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

#ifndef SIDE_MIRROR_TESTER_H
#define SIDE_MIRROR_TESTER_H

#include <vsomeip_abstract_service.h>

#include <cmath>
#include <thread>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

struct __attribute__((packed)) SideMirrorPositionData {
  float_t vertical_angle;
  float_t horizontal_angle;
};

class SideMirrorPosition {
public:
  SideMirrorPosition(float_t vertical_angle = 0, float_t horizontal_angle = 0);
  float_t getVerticalAngle();
  float_t getHorizontalAngle();
  std::vector<vsomeip::byte_t> serialize() const;

private:
  SideMirrorPositionData mData;
};

class SideMirrorService : public AbstractService {
public:
  SideMirrorService(vsomeip::instance_t instanceId);

  EventMap getEvents() const override;

  void onInit(std::shared_ptr<vsomeip::runtime> runtime,
              std::shared_ptr<vsomeip::application> app) override;

private:
  void publish(std::shared_ptr<vsomeip::runtime> runtime,
               std::shared_ptr<vsomeip::application> app);
  std::thread mThread;
};
} // namespace virtual_ecu

#endif
