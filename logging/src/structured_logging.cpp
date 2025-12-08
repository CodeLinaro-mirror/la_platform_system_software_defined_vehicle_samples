// Copyright 2023 Google LLC

// AAOS SDV structured logging API sample.
//
// A showcase of the structured logging APIs provided by the AAOS SDV PDK.

#include <iostream>

#include <sdv/structured_logging.h>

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
  STRUCTURED_LOG(kTag)
    << 0x01020304
    << 0x0102030405060708
    << "string"
    << 1.2345f;
}
