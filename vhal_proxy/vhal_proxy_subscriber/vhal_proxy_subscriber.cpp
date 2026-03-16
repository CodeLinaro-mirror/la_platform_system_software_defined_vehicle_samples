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

#include <VehicleHalTypes.h>
#include <vhal_proxy.h>

namespace android::sdv::vhal_proxy {

using ::aidl::android::hardware::automotive::vehicle::RawPropValues;
using ::aidl::android::hardware::automotive::vehicle::VehiclePropValue;

// The directory that contains the VHAL proxy configuration file.
constexpr char kDefaultConfigDir[] = "/vendor/etc/automotive/sample_vhal_configs/subscriber";
static const char kFqinStr[] =
        "vm-cdc:com.android.sdv.sample.vhalproxysubscriber.TirePressurePublisher/default";
constexpr int kMaxRetryLimit = 1;

int run_subscriber() {
    std::cout << "------- VHAL Proxy Subscriber -------\n";
    std::unique_ptr<VhalProxy> vhal_proxy =
            std::make_unique<VhalProxy>(std::vector<std::string>{kDefaultConfigDir}, kFqinStr,
                                        kMaxRetryLimit,
                                        /*for_testing */ false);

    auto callback = [&vhal_proxy](int32_t property_id, int32_t area_id) {
        ALOGD("Property changed! Property ID: %d area ID: %d", property_id, area_id);
        const auto result = vhal_proxy->ReadMessages(property_id, area_id);
        if (result.has_value()) {
            auto values = result.value();
            for (auto& prop_value : values) {
                ALOGD("Vehicle prop value received: %s", prop_value.toString().c_str());
            }
        }
    };

    // Add sleep to allow vhal proxy to subscribe to all publishers in the json
    // config file
    std::this_thread::sleep_for(std::chrono::seconds(2));
    auto result = vhal_proxy->Subscribe(callback);

    if (!result.ok()) {
        ALOGD("Error in setting notification handler");
    }

    int number;
    // To keep subscriber alive
    while (true) {
        std::cout << "Enter 0 to quit: ";
        std::cin >> number;

        // Check if the input was valid
        if (std::cin.fail()) {
            std::cerr << "Invalid input. Please enter a valid number." << std::endl;
            std::cin.clear();  // Clear the error state
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(),
                            '\n');  // Discard invalid input
            continue;
        }
        std::cout << "You entered: " << number << std::endl;
        if (!number) {
            break;
        }
    }

    vhal_proxy->Unsubscribe();

    return 0;
}

}  // namespace android::sdv::vhal_proxy

int main() {
    return android::sdv::vhal_proxy::run_subscriber();
}
