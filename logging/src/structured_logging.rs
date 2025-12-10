// Copyright 2023 Google LLC
//! AAOS SDV Rust structured logging API sample.
use structured_log::structured_log;
use structured_log::StructuredLogSection::SubsectionEnd;
use structured_log::StructuredLogSection::SubsectionStart;
use structured_log::LOG_ID_EVENTS;

// A tag to mark our log entries. We use the value defined in event.logtags file to make logcat
// present a human-readable representation.
const TAG_KEY_SAMPLE: u32 = 1234567;

// The sample logs a few different variants to structured event logs.
// To see those entries, use 'adb logcat -b events'
fn main() -> Result<(), &'static str> {
    // log a single value to structured log
    // Expected output:
    // I logging_sample_event: 5
    let res = structured_log!(TAG_KEY_SAMPLE, 5i32);
    println!("{res:?}"); // simple check if logging was successful

    // log a single value to structured log specifying the target log buffer id
    // Expected output:
    // I logging_sample_event: 15
    let res = structured_log!(log_id: LOG_ID_EVENTS, TAG_KEY_SAMPLE, 15i32);
    println!("{res:?}"); // simple check if logging was successful

    // log multiple values of multiple types
    // Expected output:
    // I logging_sample_event: [test message,10.000000]
    let res = structured_log!(TAG_KEY_SAMPLE, "test message", 10f32);
    println!("{res:?}"); // simple check if logging was successful

    // log a subsection
    // Expected output:
    // I logging_sample_event: [test message,17,[10.000000]]
    let res = structured_log!(
        TAG_KEY_SAMPLE,
        "test message",
        17i64,
        SubsectionStart,
        10f32,
        SubsectionEnd
    );
    println!("{res:?}"); // simple check if logging was successful

    // subsections can be embedded into each other or put next to each other
    // Expected output:
    // I logging_sample_event: [test message,17,[10.000000,[2,3],[20,30]]]
    let res = structured_log!(
        TAG_KEY_SAMPLE,
        "test message",
        17i64,
        SubsectionStart,
        10f32,
        SubsectionStart,
        2i32,
        3i32,
        SubsectionEnd,
        SubsectionStart,
        20i32,
        30i32,
        SubsectionEnd,
        SubsectionEnd
    );
    println!("{res:?}"); // simple check if logging was successful
    Ok(())
}
