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

#pragma once

// Normally Perfetto provides an all-in-one header but inside the Android tree we need to use
// internal headers.
#include "perfetto/tracing/tracing.h"
#include "perfetto/tracing/track_event.h"

// The set of track event categories that the example is using.
// This defines the categories in the default global namespace and can only be done once per
// program. You can define namespaced categories with `PERFETTO_DEFINE_CATEGORIES_IN_NAMESPACE` if
// you need multiple category sets.

// WARNING: If you use tracing across different compilation units, e.g. a binary and a shared
// library, you must use different namespace categories in different units. Consequently, you'll
// need to call Perfetto initialization in each compilation unit.
// Shared libraries should prefer `PERFETTO_DEFINE_CATEGORIES_IN_NAMESPACE` with namespace specific
// to the library to avoid collisions.
PERFETTO_DEFINE_CATEGORIES(
        perfetto::Category("client").SetDescription("Events in the client"),
        perfetto::Category("server.calls").SetDescription("Calls made to the server"),
        perfetto::Category("server.detailed")
                // Tags are free-form names to help with description and filtering.
                //
                // There are two special tags that make the category disabled by default:
                // "slow" - enabling the category impacts performance.
                // "debug" - verbose events that aren't useful in general case.
                .SetTags("verbose")
                .SetDescription("Detailed server events"));
