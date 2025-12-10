// Copyright 2023 Google LLC

//! SDV logging sample for C++-Rust interop.

/// A function callable from C++ that logs a message.
#[no_mangle]
pub extern "C" fn log_message_from_rust_library() {
    log_sdv_rust_lib_sample::log_message_from_rust_library();
}
