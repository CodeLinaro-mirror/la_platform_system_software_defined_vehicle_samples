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

#include <android-base/logging.h>

#include <VehicleHalTypes.h>
#include <vhal_proxy.h>

namespace android::sdv::vhal_proxy {

using ::aidl::android::hardware::automotive::vehicle::RawPropValues;
using ::aidl::android::hardware::automotive::vehicle::VehiclePropValue;

// The directory that contains the VHAL proxy configuration file.
constexpr char kDefaultConfigDir[] = "/vendor/etc/automotive/sample_vhal_configs/publisher";
static const char kFqinStr[] =
        "vm-name:com.android.sdv.sample.vhal_tests.VhalPropertyPublisher/instance";
constexpr int32_t kPropertyId = 34567;
constexpr int32_t kAreaId = 1;
constexpr int kMaxRetryLimit = 1;

int run_publisher() {
    ALOGD("Sample VHAL Proxy Publisher");
    std::cout << "------- VHAL Proxy Publisher -------\n";
    std::unique_ptr<VhalProxy> vhal_proxy =
            std::make_unique<VhalProxy>(std::vector<std::string>{kDefaultConfigDir}, kFqinStr,
                                        kMaxRetryLimit,
                                        /* for_testing */ false);

    float number;

    while (true) {
        std::cout << "Enter a floating-point number ";
        std::cin >> number;

        // Check if the input was valid
        if (std::cin.fail()) {
            if (std::cin.eof()) {
                std::cout << "Input stream closed. Exiting." << std::endl;
                break;
            }
            std::cerr << "Invalid input. Please enter a valid floating-point number." << std::endl;
            std::cin.clear();  // Clear the error state
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(),
                            '\n');  // Discard invalid input
            continue;
        }
        std::cout << "You entered: " << number << std::endl;
        RawPropValues raw_prop_value{
                .floatValues = {number},
        };
        VehiclePropValue vehicle_prop_value{.areaId = kAreaId,
                                            .prop = kPropertyId,
                                            .value = raw_prop_value};
        const auto result = vhal_proxy->WriteMessages({vehicle_prop_value});
    }

    return 0;
}

}  // namespace android::sdv::vhal_proxy

int main() {
    return android::sdv::vhal_proxy::run_publisher();
}