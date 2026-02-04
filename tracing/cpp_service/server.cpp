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

#include "android/binder_status.h"
#include "tracing_categories.h"

#include <aidl/android/sdv/samples/tracing/BnTracingSampleService.h>
#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <sdv/tracing_init.h>

#include <chrono>
#include <cstdlib>
#include <functional>
#include <numeric>
#include <random>
#include <thread>
#include <vector>

namespace {

// Does some computation and returns the number of computed elements.
int DoComputations() {
    // Meaningless randomized work to load CPU.

    std::random_device random_device;
    std::default_random_engine random_engine(random_device());
    std::uniform_int_distribution<int> dist(1, 1'000'000);
    auto gen_random = std::bind(dist, random_engine);

    size_t vec_size = gen_random();
    std::vector<int> vec1(vec_size);
    std::vector<int> vec2(vec_size);
    std::generate(vec1.begin(), vec1.end(), gen_random);
    std::generate(vec2.begin(), vec2.end(), gen_random);
    std::vector<int> vec3(vec_size);
    std::transform(vec1.begin(), vec1.end(), vec2.begin(), vec3.begin(), std::multiplies<>());
    std::reduce(vec3.begin(), vec3.end());
    return vec_size;
}

class TracingSampleService : public aidl::android::sdv::samples::tracing::BnTracingSampleService {
    ::ndk::ScopedAStatus doBusyWork(int32_t in_duration_ms) override {
        // Track event with a debug annotation with duration_ms.
        // You can add up to two annotations.
        TRACE_EVENT("server.calls", "doBusyWork", "duration_ms", in_duration_ms);
        LOG(INFO) << "doBusyWork " << in_duration_ms << std::endl;

        std::chrono::milliseconds busywork_duration(in_duration_ms);
        auto start_point = std::chrono::system_clock::now();
        while (std::chrono::system_clock::now() - start_point < busywork_duration) {
            TRACE_EVENT("server.detailed", "doBusyWork iteration");
            int elems_computed = DoComputations();
            // Counters are used to track values in time. They are showed as counter tracks.
            // You can customize the counters with units, multipliers, etc.
            TRACE_COUNTER("server.detailed", "Elements Computed", elems_computed);
        }

        return ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus eatMemory(int32_t in_size) override {
        TRACE_EVENT("server.calls", "eatMemory", "size", in_size);
        LOG(INFO) << "eatMemory " << in_size << std::endl;

        TRACE_EVENT_BEGIN("server.detailed", "Vector allocations");
        std::vector<uint8_t> vec;
        for (int i = 0; i < in_size; ++i) {
            // Inefficient on purpose. Can you spot multiple allocations in the trace?
            // NOLINTNEXTLINE(performance-inefficient-vector-operation)
            vec.push_back(0xcd);
        }
        TRACE_EVENT_END("server.detailed");

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return ndk::ScopedAStatus::ok();
    }
};

}  // namespace

int main() {
    android::base::SetDefaultTag("tracing-sample-server");
    android::base::SetMinimumLogSeverity(android::base::VERBOSE);

    android::sdv::InitPerfettoWithTrackEvents<perfetto::TrackEvent>();

    auto service = ndk::SharedRefBase::make<TracingSampleService>();

    binder_exception_t err =
            AServiceManager_addService(service->asBinder().get(), "tracing-sample-service");
    if (err != EX_NONE) {
        LOG(FATAL) << "Failed to register service: " << err;
    }

    ABinderProcess_startThreadPool();

    LOG(INFO) << "Started server thread pool";

    ABinderProcess_joinThreadPool();

    LOG(INFO) << "SDV tracing sample server quitting";

    perfetto::TrackEvent::Flush();

    return EXIT_SUCCESS;
}
