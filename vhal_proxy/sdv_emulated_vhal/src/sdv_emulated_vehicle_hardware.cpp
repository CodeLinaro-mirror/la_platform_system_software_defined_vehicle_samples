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

#define LOG_TAG "SdvEmulatedVehicleHardware"

#include "sdv_emulated_vehicle_hardware.h"

#include <android-base/logging.h>

#include <VehicleHalTypes.h>
#include <vhal_proxy.h>

namespace android::hardware::automotive::vehicle::fake {

using ::aidl::android::hardware::automotive::vehicle::SetValueRequest;
using ::aidl::android::hardware::automotive::vehicle::StatusCode;
using ::aidl::android::hardware::automotive::vehicle::VehiclePropertyChangeMode;
using ::aidl::android::hardware::automotive::vehicle::VehiclePropValue;
using ::android::sdv::vhal_proxy::VhalProxy;

constexpr std::chrono::nanoseconds kBatchingWindowNs = std::chrono::nanoseconds(10);
constexpr int kMaxAttempts = 6;

SdvEmulatedVehicleHardware::SdvEmulatedVehicleHardware(std::string service_fqin,
                                                       std::string vhal_config_dir) :
      batched_event_queue(std::make_unique<ConcurrentQueue<VehiclePropValue>>()),
      property_write_events_batching_consumer(
              std::make_unique<BatchingConsumer<VehiclePropValue>>()),
      shutdown_flag(false),
      sdv_services_thread([this, service_fqin, vhal_config_dir]() {
          SdvServicesConsumer(service_fqin, vhal_config_dir);
      }) {}

SdvEmulatedVehicleHardware::SdvEmulatedVehicleHardware(std::string service_fqin,
                                                       std::string vhal_config_dir,
                                                       std::string_view default_config_dir,
                                                       std::string_view override_config_dir,
                                                       bool force_override) :
      EmulatedVehicleHardware(default_config_dir, override_config_dir, force_override),
      batched_event_queue(std::make_unique<ConcurrentQueue<VehiclePropValue>>()),
      property_write_events_batching_consumer(
              std::make_unique<BatchingConsumer<VehiclePropValue>>()),
      shutdown_flag(false),
      sdv_services_thread([this, service_fqin, vhal_config_dir]() {
          SdvServicesConsumer(service_fqin, vhal_config_dir);
      }) {}

SdvEmulatedVehicleHardware::~SdvEmulatedVehicleHardware() {
    batched_event_queue->deactivate();
    property_write_events_batching_consumer->requestStop();
    property_write_events_batching_consumer->waitStopped();
    property_write_events_batching_consumer.reset();
    batched_event_queue.reset();

    std::unique_lock<std::mutex> lock(shutdown_mutex);
    shutdown_flag = true;
    shutdown_cv.notify_all();
    if (sdv_services_thread.joinable()) {
        sdv_services_thread.join();
    }
}

StatusCode SdvEmulatedVehicleHardware::setValues(std::shared_ptr<const SetValuesCallback> callback,
                                                 const std::vector<SetValueRequest>& requests) {
    for (auto& request : requests) {
        VehiclePropValue value = request.value;
        batched_event_queue->push(std::move(value));
    }
    return EmulatedVehicleHardware::setValues(callback, requests);
}

void SdvEmulatedVehicleHardware::SdvServicesConsumer(std::string service_fqin,
                                                     std::string vhal_config_dir) {
    VhalProxy vhal_proxy = VhalProxy({vhal_config_dir}, service_fqin, /*is_debug*/ true);

    property_write_events_batching_consumer
            ->run(batched_event_queue.get(), kBatchingWindowNs,
                  [&vhal_proxy](std::vector<VehiclePropValue> batched_events) {
                      vhal_proxy.WriteMessages(batched_events);
                  });

    VhalProxy::PropertyChangeCallback callback = [&vhal_proxy, this](int32_t property_id,
                                                                     int32_t area_id) {
        const auto result = vhal_proxy.ReadMessages(property_id, area_id);
        if (result.has_value()) {
            auto values = result.value();
            for (auto& event : values) {
                int32_t property_id = event.prop;
                auto updated_value = mValuePool->obtain(event);
                updated_value->prop = property_id;
                updated_value->areaId = event.areaId;
                updated_value->status = event.status;
                updated_value->timestamp = event.timestamp;
                copyVehicleRawValue(&updated_value->value, event.value);

                auto config_result = mServerSidePropStore->getConfig(property_id);
                if (!config_result.ok()) {
                    ALOGD("Received value for unknown property: %d", property_id);
                    continue;
                }

                // Do not generate property change event for continuous properties since
                // we will have a separate recurrentTimer generating them.
                VehiclePropertyStore::EventMode event_mode =
                        config_result.value()->changeMode == VehiclePropertyChangeMode::CONTINUOUS
                        ? VehiclePropertyStore::EventMode::NEVER
                        : VehiclePropertyStore::EventMode::ALWAYS;

                auto write_result =
                        mServerSidePropStore->writeValue(std::move(updated_value),
                                                         /*updateStatus=*/true, event_mode);
                if (!write_result.ok()) {
                    ALOGE("Failed to write value from SDV services, error: %s, status: %d",
                          getErrorMsg(write_result).c_str(), getIntErrorCode(write_result));
                    continue;
                }
                ALOGD("Vehicle prop value received: %s", event.toString().c_str());
            }
        }
    };

    for (int i = 0; i < kMaxAttempts; ++i) {
        const auto result = vhal_proxy.Subscribe(callback);
        if (result.ok()) {
            break;
        }
        ALOGW("Error registering callback: %s", result.error().message().c_str());
        // Use exponential backoff to retry
        std::this_thread::sleep_for(std::chrono::seconds(static_cast<int>(pow(2, i))));
    }

    std::unique_lock<std::mutex> lock(shutdown_mutex);
    shutdown_cv.wait(lock, [this] { return shutdown_flag; });
    vhal_proxy.Unsubscribe();
}

}  // namespace android::hardware::automotive::vehicle::fake
