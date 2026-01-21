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

#include "counter_tester.h"

#include <netinet/in.h>

#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <thread>

namespace virtual_ecu {

CounterService::CounterService()
    : AbstractService(SomeIpIdentifier{.serviceId = COUNTER_SERVICE_ID,
                                       .instanceId = COUNTER_SERVICE_INSTANCE,
                                       .major = 1,
                                       .minor = 0}),
      mCounter(250, 0), mStop(false), mTerminate(false) {}

CounterService::~CounterService() {}

void CounterService::onVsomeipAvailabilityChange(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    vsomeip::service_t, vsomeip::instance_t, bool) {}

void CounterService::onVsomeipRequest(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &request) {
  auto payload = request->get_payload();
  auto method = request->get_method();
  LOG_I("CounterService::onVsomeipMessage(): method=%x, %i bytes", method,
        payload->get_length());

  if (method == COUNTER_SERVICE_METHOD_TRIGGER) {
    auto new_load = CounterLoad(payload);
    LOG_I("New counter setting -> counter=%i, interval=%i",
          new_load.getCounter(), new_load.getInterval());
    loadCounter(new_load);
  } else if (method == COUNTER_SERVICE_METHOD_STOP) {
    LOG_I("Stopping counter");
    mStop = true;
  }
}

void CounterService::onVsomeipMessage(
    std::shared_ptr<vsomeip::runtime>, std::shared_ptr<vsomeip::application>,
    const std::shared_ptr<vsomeip::message> &) {}

std::vector<vsomeip::method_t> CounterService::getMethods() const {
  return std::vector<vsomeip::method_t>(
      {COUNTER_SERVICE_METHOD_TRIGGER, COUNTER_SERVICE_METHOD_STOP});
}

EventMap CounterService::getEvents() const {
  EventMap events = EventMap();
  const std::set<vsomeip::eventgroup_t> eventgroup_tick = {
      COUNTER_SERVICE_EVENTGROUP_ALL};
  const std::set<vsomeip::eventgroup_t> eventgroup_overflow = {
      COUNTER_SERVICE_EVENTGROUP_ALL, COUNTER_SERVICE_EVENTGROUP_OVERFLOW};

  events[COUNTER_SERVICE_EVENT_TICK] = eventgroup_tick;
  events[COUNTER_SERVICE_EVENT_OVERFLOW] = eventgroup_overflow;

  return events;
}

std::vector<SomeIpIdentifier> CounterService::getRequestedServices() const {
  return {};
}

void CounterService::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                            std::shared_ptr<vsomeip::application> app) {
  mThread = std::thread(&CounterService::tick, this, runtime, app);
}

void CounterService::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  mTerminate = true;
  mStop = true;
  mRunning.notify_one();
  mThread.join();
}

void CounterService::loadCounter(CounterLoad &load) {
  std::unique_lock<std::mutex> lock(mCounterMutex);
  mCounter = load;
  lock.unlock();
  mRunning.notify_one();
  mStop = false;
}

void CounterService::tick(std::shared_ptr<vsomeip::runtime> runtime,
                          std::shared_ptr<vsomeip::application> app) {
  while (!mTerminate) {
    bool overflow = false;
    std::unique_lock<std::mutex> keep_waiting(mRunningMutex);

    LOG_I("Waiting for counter setting");
    mRunning.wait(keep_waiting);

    while (!mStop && !overflow) {
      std::unique_lock<std::mutex> lock(mCounterMutex);
      auto sleep_time = mCounter.getInterval();
      overflow = mCounter.tick();
      LOG_I("Thread sleep_time=%i counter=%i overflow=%s", sleep_time,
            mCounter.getCounter(), overflow ? "true" : "false");
      auto payload_data = mCounter.serialize();
      lock.unlock();
      auto payload = runtime->create_payload(payload_data);
      app->notify(getServiceId(), getInstanceId(), COUNTER_SERVICE_EVENT_TICK,
                  payload);

      if (overflow) {
        auto payload = runtime->create_payload();
        app->notify(getServiceId(), getInstanceId(),
                    COUNTER_SERVICE_EVENT_OVERFLOW, payload);
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(sleep_time));
      }
    }
  }
}

/******************* CounterLoad **************/

CounterLoad::CounterLoad(uint8_t interval, uint32_t counter) {
  mData.interval = interval;
  mData.counter = counter;
}

CounterLoad::CounterLoad(const std::shared_ptr<vsomeip::payload> &payload) {
  auto payload_data = payload->get_data();
  uint8_t interval = payload_data[0];
  uint32_t counter = ntohl(*(reinterpret_cast<uint32_t *>(&payload_data[1])));
  mData.interval = interval;
  mData.counter = counter;
}

std::vector<vsomeip::byte_t> CounterLoad::serialize() const {
  uint8_t serialized_data[5];
  serialized_data[0] = mData.interval;
  uint32_t serialized_counter = htonl(mData.counter);
  memcpy(&serialized_data[1], &serialized_counter, sizeof(serialized_counter));

  return std::vector<vsomeip::byte_t>(serialized_data, serialized_data + 5);
}

bool CounterLoad::tick() {
  if (mData.counter > 0) {
    mData.counter--;
  }

  return mData.counter == 0;
}
} // namespace virtual_ecu

using namespace virtual_ecu;

int main() {
  VirtualEcuBase ecu = VirtualEcuBase({std::make_shared<CounterService>()},
                                      COUNTER_SERVICE_NAME);
  ecu.start();
  return 0;
}