// Copyright 2025 Google LLC

#pragma once

#include <sdv/service_bundle.h>

#include <sdv/context.hpp>

namespace android::sdv::samples::logging {

/// Interface of LoggingWithCustomTag.
class LoggingWithCustomTag : public android::sdv::service_bundle::ServiceBundle {
public:
    LoggingWithCustomTag(sdv_comms::ctx::Context context);

    void onStart() override;
    void onStop() override;
};
}  // namespace android::sdv::samples::logging
