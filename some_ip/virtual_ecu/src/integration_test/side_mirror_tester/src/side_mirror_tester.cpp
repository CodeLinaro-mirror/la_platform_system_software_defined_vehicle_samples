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

#include "side_mirror_tester.h"

#include <netinet/in.h>

#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <cmath>

namespace virtual_ecu {

SideMirrorService::SideMirrorService(vsomeip::instance_t instanceId)
    : AbstractService(SomeIpIdentifier{.serviceId = SIDE_MIRROR_SERVICE_ID,
                                       .instanceId = instanceId,
                                       .major = 1,
                                       .minor = 0}) {}

EventMap SideMirrorService::getEvents() const {
  EventMap events = EventMap();
  const std::set<vsomeip::eventgroup_t> eventgroup = {SIDE_MIRROR_EVENTGROUP};
  events[SIDE_MIRROR_EVENT] = eventgroup;
  return events;
}

void SideMirrorService::publish(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app) {
  while (true) {
    SideMirrorPosition sideMirrorPosition;
    if (getInstanceId() == SIDE_MIRROR_LEFT_INSTANCE) {
      sideMirrorPosition = SideMirrorPosition(10.0, 10.0);
    } else {
      sideMirrorPosition = SideMirrorPosition(20.0, 20.0);
    }
    LOG_I("Side Mirror Position (%s side): Vertical_angle=%f, "
          "Horizontal_angle=%f",
          getInstanceId() == SIDE_MIRROR_LEFT_INSTANCE ? "left" : "right",
          sideMirrorPosition.getVerticalAngle(),
          sideMirrorPosition.getHorizontalAngle());
    auto payload_data = sideMirrorPosition.serialize();
    auto payload = runtime->create_payload(payload_data);
    app->notify(getServiceId(), getInstanceId(), SIDE_MIRROR_EVENT, payload);
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
  }
}

void SideMirrorService::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                               std::shared_ptr<vsomeip::application> app) {
  mThread = std::thread(&SideMirrorService::publish, this, runtime, app);
}

/******************* SideMirrorPosition **************/

SideMirrorPosition::SideMirrorPosition(float_t vertical_angle,
                                       float_t horizontal_angle) {
  mData.vertical_angle = vertical_angle;
  mData.horizontal_angle = horizontal_angle;
}

float_t SideMirrorPosition::getVerticalAngle() { return mData.vertical_angle; }

float_t SideMirrorPosition::getHorizontalAngle() {
  return mData.horizontal_angle;
}

std::vector<vsomeip::byte_t> SideMirrorPosition::serialize() const {
  uint8_t serialized_data[8];

  /// Not guaranteed to be portable, but good enough for testing
  union SerializeUnion {
    float_t f;
    uint32_t u;
  } sUnion;

  sUnion.f = mData.vertical_angle;
  uint32_t serialized_v_angle = htonl(sUnion.u);
  memcpy(serialized_data, &serialized_v_angle, sizeof(serialized_v_angle));

  sUnion.f = mData.horizontal_angle;
  uint32_t serialized_h_angle = htonl(sUnion.u);
  memcpy(&serialized_data[4], &serialized_h_angle, sizeof(serialized_h_angle));

  return std::vector<vsomeip::byte_t>(serialized_data, serialized_data + 8);
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase(
      {std::make_shared<SideMirrorService>(SIDE_MIRROR_LEFT_INSTANCE),
       std::make_shared<SideMirrorService>(SIDE_MIRROR_RIGHT_INSTANCE)},
      SIDE_MIRROR_SERVICE_NAME);
  ecu.start();
  return 0;
}