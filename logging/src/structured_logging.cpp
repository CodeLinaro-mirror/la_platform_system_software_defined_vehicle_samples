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

// AAOS SDV structured logging API sample.
//
// A showcase of the structured logging APIs provided by the AAOS SDV PDK.

#include <sdv/structured_logging.h>

#include <iostream>

int main() {
    // Structured logging sample. See the README.md for more details.

    // A numeric tag ID attached to the log message. Set it to a number unique
    // within the entire system. Check /system/etc/event-log-tags file in the
    // built Android image to see which values are already in use.
    //
    // The 1000000-2000000 range is reserved for partners and others who want to
    // define their own log tags without conflicting with the core platform. See
    // https://cs.android.com/android/platform/superproject/+/master:system/logging/logcat/event.logtags;l=161
    constexpr int kTag = 1234567;
    STRUCTURED_LOG(kTag) << 0x01020304 << 0x0102030405060708 << "string" << 1.2345f;
}
