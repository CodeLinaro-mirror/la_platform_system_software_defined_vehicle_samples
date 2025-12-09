// Copyright 2025 Google LLC

#include "logging_with_custom_log_tag.hpp"

#include <sdv/logging.h>
#include <sdv/sb_macro.h>

// Registers service bundle to receive lifecycle events.
// Logger initialization is done within the macro on Service Bundle creation.
// The log tag is read from the `sdv_service_bundles_manifest.textproto`.
REGISTER_SERVICE_BUNDLE(android::sdv::samples::logging::LoggingWithCustomTag);
