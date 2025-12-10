// Copyright 2025 Google LLC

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
// `com_sdv_google_sample_logging_LoggingSampleServiceBundleCpp_instance`.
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
