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

#ifndef PUBSUB_BENCHMARK_H
#define PUBSUB_BENCHMARK_H

#include <vsomeip_abstract_service.h>

#include <cstdint>
#include <thread>
#include <vector>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

struct OutflowTestParams {
  uint32_t interval_ms = 0;
  uint32_t num_bursts = 0;
  uint32_t msg_per_burst = 0;
  std::vector<uint8_t> outflow_payload;
};

class PubSubBenchmarkService : public AbstractService {
public:
  PubSubBenchmarkService();
  virtual ~PubSubBenchmarkService();

  virtual void onVsomeipAvailabilityChange(
      std::shared_ptr<vsomeip::runtime> runtime,
      std::shared_ptr<vsomeip::application> app, vsomeip::service_t service,
      vsomeip::instance_t instance, bool is_available) override;

  virtual void
  onVsomeipRequest(std::shared_ptr<vsomeip::runtime> runtime,
                   std::shared_ptr<vsomeip::application> app,
                   const std::shared_ptr<vsomeip::message> &msg) override;

  virtual void
  onVsomeipMessage(std::shared_ptr<vsomeip::runtime> runtime,
                   std::shared_ptr<vsomeip::application> app,
                   const std::shared_ptr<vsomeip::message> &msg) override;

  virtual std::vector<SomeIpIdentifier> getRequestedServices() const override;

  virtual EventMap getEvents() const override;

  virtual std::vector<vsomeip::method_t> getMethods() const override;

  virtual void onStop(std::shared_ptr<vsomeip::application> app) override;

private:
  std::atomic_bool stop;
  std::atomic_bool outflow_test_in_progress;
  std::atomic_bool inflow_test_in_progress;
  std::atomic_bool simulated_outflow_test_in_progress;
  std::atomic_bool group_message_benchmark_in_progress;

  void start_outflow_test(std::shared_ptr<vsomeip::runtime> runtime,
                          std::shared_ptr<vsomeip::application> app,
                          uint32_t interval_ms, uint32_t num_bursts,
                          uint32_t msg_per_burst, uint16_t methodId,
                          std::vector<uint8_t> outflow_payload);
  void sendResponseOk(std::shared_ptr<vsomeip::runtime> runtime,
                      std::shared_ptr<vsomeip::application> app,
                      const std::shared_ptr<vsomeip::message> &msg);

  OutflowTestParams parseOutflowParams(const vsomeip::payload &payload);

  void handleOutflowRequest(std::shared_ptr<vsomeip::runtime> runtime,
                            std::shared_ptr<vsomeip::application> app,
                            const std::shared_ptr<vsomeip::message> &msg);
  void handleInflowRequest(std::shared_ptr<vsomeip::runtime> runtime,
                           std::shared_ptr<vsomeip::application> app,
                           const std::shared_ptr<vsomeip::message> &msg);
  void handleStopRequest(std::shared_ptr<vsomeip::runtime> runtime,
                         std::shared_ptr<vsomeip::application> app,
                         const std::shared_ptr<vsomeip::message> &msg);
  void handleSimulatedDistributionOutflowRequest(
      std::shared_ptr<vsomeip::runtime> runtime,
      std::shared_ptr<vsomeip::application> app,
      const std::shared_ptr<vsomeip::message> &msg);
  void handleGroupMessageBenchmarkRequest(
      std::shared_ptr<vsomeip::runtime> runtime,
      std::shared_ptr<vsomeip::application> app,
      const std::shared_ptr<vsomeip::message> &msg);
  bool parseSimulatedDistributionPayload(const vsomeip::payload &payload,
                                         uint32_t &message_count,
                                         std::vector<uint32_t> &message_ids,
                                         std::vector<float> &probabilities);
  void start_simulated_outflow_test(std::shared_ptr<vsomeip::runtime> runtime,
                                    std::shared_ptr<vsomeip::application> app,
                                    uint32_t message_count,
                                    std::vector<uint32_t> message_ids,
                                    std::vector<float> probabilities);
  void start_group_message_benchmark(std::shared_ptr<vsomeip::runtime> runtime,
                                     std::shared_ptr<vsomeip::application> app,
                                     uint32_t message_count,
                                     bool use_group_message);
};
} // namespace virtual_ecu

#endif
