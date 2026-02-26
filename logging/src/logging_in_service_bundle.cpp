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

#include "logging_in_service_bundle.hpp"

#include "library_logging.h"

#include <sdv/logging.h>
#include <sdv/sb_macro.h>

#include <iostream>

extern "C" void log_message_from_rust_library();

using android::sdv::samples::logging::LoggingServiceBundle;

// Registers service bundle to receive lifecycle events.
// Logger initialization is done within the macro on Service Bundle creation.
// The log tag is derived from Service Bundle FQIN and will be
// `com_android_sdv_sample_logging_LoggingSampleServiceBundleCpp_instance`.
REGISTER_SERVICE_BUNDLE(LoggingServiceBundle);

namespace android::sdv::samples::logging {
LoggingServiceBundle::LoggingServiceBundle([[maybe_unused]] sdv_comms::ctx::Context context) :
      ServiceBundle(context) {
    LOG(INFO) << "Logging sample service bundle CPP successfully created!";
}

void LoggingServiceBundle::onStart() {
    LOG(INFO) << "Logging sample service bundle CPP successfully started!";
    log_message_from_rust_library();
}

void LoggingServiceBundle::onStop() {
    LOG(INFO) << "Logging sample service bundle CPP successfully stopped!";
}

LoggingServiceBundle::~LoggingServiceBundle() {
    LOG(INFO) << "Logging sample service bundle CPP successfully destructed!";
}
}  // namespace android::sdv::samples::logging
