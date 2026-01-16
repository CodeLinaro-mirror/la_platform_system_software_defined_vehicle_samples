/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <ConcurrentQueue.h>
#include <EmulatedVehicleHardware.h>
#include <VehicleHalTypes.h>

#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace android::hardware::automotive::vehicle::fake {

class SdvEmulatedVehicleHardware : public EmulatedVehicleHardware {
public:
  SdvEmulatedVehicleHardware(std::string service_fqin,
                             std::string vhal_config_dir);
  SdvEmulatedVehicleHardware(std::string service_fqin,
                             std::string vhal_config_dir,
                             std::string_view default_config_dir,
                             std::string_view override_config_dir,
                             bool force_override);
  ~SdvEmulatedVehicleHardware();

  // Set property values asynchronously. Server could return before the property
  // set requests are sent to vehicle bus or before property set confirmation is
  // received. The callback is safe to be called after the function returns and
  // is safe to be called in a different thread.
  aidl::android::hardware::automotive::vehicle::StatusCode
  setValues(std::shared_ptr<const SetValuesCallback> callback,
            const std::vector<
                aidl::android::hardware::automotive::vehicle::SetValueRequest>
                &requests) override;

private:
  // ConcurrentQueue is thread-safe.
  std::unique_ptr<ConcurrentQueue<
      aidl::android::hardware::automotive::vehicle::VehiclePropValue>>
      batched_event_queue;
  // BatchingConsumer is thread-safe.
  std::unique_ptr<BatchingConsumer<
      aidl::android::hardware::automotive::vehicle::VehiclePropValue>>
      property_write_events_batching_consumer;
  std::mutex shutdown_mutex;
  std::condition_variable shutdown_cv;
  bool shutdown_flag;
  std::thread sdv_services_thread;
  void SdvServicesConsumer(std::string service_fqin,
                           std::string vhal_config_dir);
};

} // namespace android::hardware::automotive::vehicle::fake
