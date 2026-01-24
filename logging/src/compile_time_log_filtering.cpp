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

// AAOS SDV compile-time log filtering API sample.
//
// A showcase of the compile-time options for removing logs from the executable,
// supported by the AAOS SDV PDK.

#include <iostream>

// Disable all logs with levels VERBOSE/DEBUG. The condition is a compile-time
// constant, so the compiler can optimize it out.
//
// The preferred way of configuring this is by setting the "cppflags:" attribute
// in Android.bp file instead of #define. See Android.bp file for an example.
//
// See android::base::LogLevel for a list of available values.
#define SDV_LOG_MINIMUM_COMPILE_TIME_SEVERITY INFO
#include <sdv/logging.h>

int call_with_side_effects() {
    std::cout << "Hello!\n";
    return 42;
}

int main() {
    // Side effects for logs disabled this way will *not* run.
    LOG(VERBOSE) << "test VERBOSE log " << call_with_side_effects();
    LOG(DEBUG) << "test DEBUG log";
    LOG(INFO) << "test INFO log";
    LOG(WARNING) << "test WARNING log";
    LOG(ERROR) << "test ERROR log";

    // LOG(FATAL) terminates the application and can't be filtered out.
    LOG(FATAL) << "test FATAL log";
}
