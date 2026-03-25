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

#define LOG_TAG "SdvEmulatedVehicleService"

#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>

#include <DefaultVehicleHal.h>
#include <sdv_emulated_vehicle_hardware.h>

namespace android::hardware::automotive::vehicle::fake {

using ::aidl::android::hardware::automotive::vehicle::IVehicle;

constexpr char kVhalProxyConfigDir[] = "/vendor/etc/automotive/sdv_vhal_proxy_config/sample";
constexpr char kDefaultConfigDir[] = "/vendor/etc/automotive/vhalconfig/";
constexpr char kOverrideConfigDir[] = "/vendor/etc/automotive/sdv_vhal_proxy_config/";
static const char kFqinStr[] =
        "vm-cdc:com.android.sdv.sample.vhal_proxy_emulated.VehicleService/default";
constexpr int kThreadCount = 4;

int main() {
    ALOGI("Starting thread pool...");
    if (!ABinderProcess_setThreadPoolMaxThreadCount(kThreadCount)) {
        ALOGE("%s", "failed to set thread pool max thread count");
        return 1;
    }
    ABinderProcess_startThreadPool();

    auto hardware =
            std::make_unique<SdvEmulatedVehicleHardware>(kFqinStr, kVhalProxyConfigDir,
                                                         kDefaultConfigDir, kOverrideConfigDir,
                                                         /*force_override=*/false);
    auto vhal = ::ndk::SharedRefBase::make<DefaultVehicleHal>(std::move(hardware));

    ALOGI("SDV Emulated Vehicle Service: Registering as service...");
    std::string service_name = IVehicle::descriptor;
    service_name.append("/default");
    binder_exception_t err =
            AServiceManager_addService(vhal->asBinder().get(), service_name.c_str());
    if (err != EX_NONE) {
        ALOGE("failed to register android.hardware.automotive.vehicle service, "
              "exception: %d",
              err);
        return 1;
    }

    ALOGI("SDV Emulated Vehicle Service Ready");

    ABinderProcess_joinThreadPool();

    ALOGI("SDV Emulated Vehicle Service Exiting");

    return 0;
}

}  // namespace android::hardware::automotive::vehicle::fake

int main() {
    android::hardware::automotive::vehicle::fake::main();
}