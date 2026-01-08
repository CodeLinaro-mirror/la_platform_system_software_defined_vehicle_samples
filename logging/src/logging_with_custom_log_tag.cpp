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

#include "logging_with_custom_log_tag.hpp"

#include "library_logging.h"

#include <sdv/logging.h>

#include <iostream>

namespace android::sdv::samples::logging {
LoggingWithCustomTag::LoggingWithCustomTag([[maybe_unused]] sdv_comms::ctx::Context context) :
      ServiceBundle(context) {
    LOG(INFO) << "Logging with custom log tag sample service bundle CPP successfully created!";
}

void LoggingWithCustomTag::onStart() {
    LOG(INFO) << "Logging with custom log tag sample service bundle CPP successfully started!";
}

void LoggingWithCustomTag::onStop() {
    LOG(INFO) << "Logging with custom log tag sample service bundle CPP successfully stopped!";
}

}  // namespace android::sdv::samples::logging
