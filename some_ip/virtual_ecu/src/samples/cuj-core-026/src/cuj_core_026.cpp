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

#include "cuj_core_026.h"

#include <netinet/in.h>

#include <stdlib.h>
#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <thread>

static constexpr std::array<vsomeip::byte_t, 3> kBomUtf8 = {0xEF, 0xBB, 0xBF};

// System property name for publication message load size.
static const std::string ENV_VAR_LOAD_SIZE = "CUJ26_LOAD_SIZE";

static const std::string ENV_VAR_INTERVAL = "CUJ26_PUB_INTERVAL_MS";

static const std::string ENV_VAR_PUB_AMOUNT_PER_INTERVAL = "CUJ26_PUB_AMOUNT";

constexpr vsomeip::service_t cuj26SdvServiceId = 0x0029;
constexpr vsomeip::instance_t cuj26SdvInstanceId = 0x0001;

constexpr vsomeip::event_t kSubscribeCuj26SdvEvent = 34;
constexpr vsomeip::eventgroup_t kSubscribeCuj26SdvEventGroup = 0x291;

namespace virtual_ecu {

CujCore026Service::CujCore026Service(std::string value,
                                     std::vector<uint8_t> load,
                                     uint32_t pub_interval, uint32_t pub_count)
    : AbstractService(SomeIpIdentifier{.serviceId = CUJ_CORE_026_SERVICE_ID,
                                       .instanceId = CUJ_CORE_026_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}),
      mCujEvent(value, load), pub_interval(pub_interval), pub_count(pub_count),
      mTerminate(false) {}

CujCore026Service::~CujCore026Service() {}

void CujCore026Service::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>,
    std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
    vsomeip::instance_t instance, bool is_available) {
  if (service == cuj26SdvServiceId && instance == cuj26SdvInstanceId &&
      is_available) {
    SomeIpIdentifier publishingService{.serviceId = cuj26SdvServiceId,
                                       .instanceId = cuj26SdvInstanceId,
                                       .major = 1,
                                       .minor = 0};
    subscribe(app, publishingService, kSubscribeCuj26SdvEventGroup,
              kSubscribeCuj26SdvEvent);
  }
}

void CujCore026Service::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &msg) {
  auto methodId = msg->get_method();
  auto payload = msg->get_payload();
  LOG_I("CujCore26Service::onVsomeipMessage(): method=%x", methodId);
  if (methodId == kSubscribeCuj26SdvEvent) {
    LOG_I("[EVENT SUBSCRIBER] [CujCore26SdvPayload] Received payload with "
          "length %i",
          payload->get_length());
  } else {
    LOG_I("Received unknown message with ID %d", methodId);
  }
}

std::vector<SomeIpIdentifier> CujCore026Service::getRequestedServices() const {
  SomeIpIdentifier cuj26SdvService;
  cuj26SdvService.serviceId = cuj26SdvServiceId;
  cuj26SdvService.instanceId = cuj26SdvInstanceId;
  cuj26SdvService.major = 1;
  cuj26SdvService.minor = 0;
  return {cuj26SdvService};
}

EventMap CujCore026Service::getEvents() const {
  EventMap events = EventMap();
  events[CUJ_CORE_026_SERVICE_EVENT] = {CUJ_CORE_026_SERVICE_EVENTGROUP};
  return events;
}

void CujCore026Service::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                               std::shared_ptr<vsomeip::application> app) {
  mThread = std::thread(&CujCore026Service::produce, this, runtime, app);
}

void CujCore026Service::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  mTerminate = true;
  mThread.join();
}

void CujCore026Service::produce(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app) {
  auto payload_data = mCujEvent.serialize();
  auto payload = runtime->create_payload(payload_data);
  while (!mTerminate) {
    for (int i = 0; i < pub_count; ++i) {
      LOG_I("Publishing payload with size %zu.", payload_data.size());
      app->notify(getServiceId(), getInstanceId(), CUJ_CORE_026_SERVICE_EVENT,
                  payload);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(pub_interval));
  }
}

/******************* Cuj26Event **************/

Cuj26Event::Cuj26Event(std::string value, std::vector<uint8_t> load) {
  mData.value = value;
  mData.load = load;
}

std::vector<vsomeip::byte_t> Cuj26Event::serialize() const {
  std::vector<vsomeip::byte_t> payload;
  const auto result_string_length = mData.value.length();
  payload.reserve(mData.value.length() + kBomUtf8.size() +
                  (sizeof(uint8_t) * 2));

  // Put overall string size (string length in bytes + BOM size + null byte)
  const uint8_t ne_length = mData.value.length() + kBomUtf8.size() + 1;
  payload.push_back(ne_length);

  // Put BOM
  payload.insert(payload.cend(), kBomUtf8.cbegin(), kBomUtf8.cend());

  // Put `value` string
  payload.insert(payload.cend(), mData.value.cbegin(), mData.value.cend());
  payload.push_back('\0');

  // Put array size
  uint32_t serialized_array_length = htonl(mData.load.size());
  uint8_t serialized_length_bytes[4];
  memcpy(serialized_length_bytes, &serialized_array_length,
         sizeof(serialized_array_length));
  for (int i = 0; i < 4; ++i) {
    payload.push_back(serialized_length_bytes[i]);
  }

  // Put load array
  payload.insert(payload.cend(), mData.load.cbegin(), mData.load.cend());

  return payload;
}
} // namespace virtual_ecu

using namespace virtual_ecu;

uint32_t get_numeric_env_var(std::string const &var_key, long max_value,
                             long default_value) {
  char *var_value;
  var_value = getenv(var_key.c_str());
  if (var_value == NULL) {
    return default_value;
  }
  long long_value = std::atol(var_value);
  if (long_value >= 0 && long_value <= max_value) {
    return long_value;
  } else {
    return default_value;
  }
}

std::vector<uint8_t> create_load() {
  uint32_t load_size =
      get_numeric_env_var(ENV_VAR_LOAD_SIZE, 1'000'000, 300'000);
  return std::vector<uint8_t>(load_size, 42);
}

uint32_t get_communication_interval_in_millis() {
  return get_numeric_env_var(ENV_VAR_INTERVAL, 100'000, 3'000);
}

uint32_t get_publications_amount_per_interval() {
  return get_numeric_env_var(ENV_VAR_PUB_AMOUNT_PER_INTERVAL, 100, 1);
}

int main() {
  VirtualEcuBase ecu = VirtualEcuBase(
      {std::make_shared<CujCore026Service>(
          "42", create_load(), get_communication_interval_in_millis(),
          get_publications_amount_per_interval())},
      CUJ_CORE_026_SERVICE_NAME);
  ecu.start();
  return 0;
}