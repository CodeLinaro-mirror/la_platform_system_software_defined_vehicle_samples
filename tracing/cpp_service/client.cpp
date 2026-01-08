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

#include "aidl/android/sdv/samples/tracing/ITracingSampleService.h"
#include "perfetto/tracing/track_event.h"
#include "tracing_categories.h"

#include <aidl/android/sdv/samples/tracing/BnTracingSampleService.h>
#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <sdv/tracing_init.h>

#include <chrono>

int main() {
    android::base::SetDefaultTag("tracing-sample-client");
    android::base::SetMinimumLogSeverity(android::base::VERBOSE);

    android::sdv::InitPerfettoWithTrackEvents<perfetto::TrackEvent>();

    // Begin a slice. The first argument is the category, the second is the name.
    // Slices in Perfetto are a type of event to represent nested, time bounded operations.
    TRACE_EVENT_BEGIN("client", "Search for service");
    auto service = aidl::android::sdv::samples::tracing::ITracingSampleService::fromBinder(
            ndk::SpAIBinder(AServiceManager_checkService("tracing-sample-service")));
    // Close the current slice in the category.
    TRACE_EVENT_END("client");
    if (!service) {
        LOG(FATAL) << "Couldn't connect to tracing-sample-service";
    }

    std::chrono::seconds run_duration(10);
    LOG(INFO) << "Running for " << run_duration.count() << " sec" << std::endl;

    auto start_point = std::chrono::system_clock::now();
    while (std::chrono::system_clock::now() - start_point < run_duration) {
        // Start a slice that will get closed at the end of the scope.
        TRACE_EVENT("client", "Call iteration");

        // We use inner scopes here for tracing events for calls.
        {
            LOG(INFO) << "Call doBusyWork";
            TRACE_EVENT("client", "Call doBusyWork");
            const auto status = service->doBusyWork(500);
            if (!status.isOk()) {
                LOG(FATAL) << "Call failed: " << status;
            }
        }

        {
            LOG(INFO) << "Call eatMemory";
            TRACE_EVENT("client", "Call eatMemory");
            const auto status = service->eatMemory(5 * 1024 * 1024);
            if (!status.isOk()) {
                LOG(FATAL) << "Call failed: " << status;
            }
        }
    }

    // Instant events have zero duration. They are drawn as markers on the track.
    TRACE_EVENT_INSTANT("client", "Exiting");

    // Flush at the end to make sure the last tracing event is closed.
    perfetto::TrackEvent::Flush();

    return EXIT_SUCCESS;
}
