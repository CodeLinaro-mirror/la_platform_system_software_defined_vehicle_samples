// Copyright 2025 Google LLC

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
