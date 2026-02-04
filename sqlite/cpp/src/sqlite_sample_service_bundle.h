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

// AAOS SDV sqlite API sample.

#pragma once

#include <sdv/service_bundle.h>

#include <sqlite3.h>

#include <sdv/context.hpp>

namespace android::sdv::samples::sqlite {

/// Sample implementation of the service bundle interface.
class SQLiteSampleServiceBundle : public android::sdv::service_bundle::ServiceBundle {
public:
    SQLiteSampleServiceBundle(sdv_comms::ctx::Context context);

    void onStart() override;

    void onStop() override;

    ~SQLiteSampleServiceBundle();

private:
    sqlite3* mDb = nullptr;
};
}  // namespace android::sdv::samples::sqlite
