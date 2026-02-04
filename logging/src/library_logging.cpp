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

// AAOS SDV logging API sample.
//
// An example of overriding the log tag for a software module (library).

// When LOG_TAG macro is defined at the point of including sdv/logging.h (using
// a cppflags: entry in Android.bp is recommended), all LOG() statements in the
// file will use LOG_TAG value as the tag (filtering name).
//
// When LOG_TAG is not defined, the value configured by the executable with
// SetDefaultTag() will be used, or the getprogname() result if the executable
// did not call SetDefaultTag().
#define LOG_TAG "sdv_library"
#include <sdv/logging.h>

extern "C" void log_message_from_cpp_library() {
    LOG(VERBOSE) << "VERBOSE log from C++ library";
    LOG(DEBUG) << "DEBUG log from C++ library";
    LOG(INFO) << "INFO log from C++ library";
    LOG(WARNING) << "WARNING log from C++ library";
    LOG(ERROR) << "ERROR log from C++ library";
}
