// Copyright 2023 Google LLC

// AAOS SDV logging API sample.
//
// An example of overriding the log tag for a software module (library).

#pragma once

// An example function that logs something from library code.
//
// Marked as extern "C" only to allow calling from Rust code.
extern "C" void log_message_from_cpp_library();
