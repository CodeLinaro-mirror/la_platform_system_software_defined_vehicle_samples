<!--
  Copyright (C) 2026 The Android Open Source Project

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
-->

# Tracing sample

This sample demonstrates tracing instrumentation for SDV services.

Tracing is a helpful tool for understanding how a system works by tracking
events and counters across the stack. [Perfetto](https://perfetto.dev/) is our
tracing tool of choice. Perfetto is the primary tracing tool for Android, and it
can gather data from a variety of system sources and app instrumentation.

The sample is organized in several folders:

*   `cpp_service` contains C++ client and server instrumented with
    [Perfetto Tracing SDK](https://perfetto.dev/docs/instrumentation/tracing-sdk).
*   `rust_service` with a client and server in Rust using the
    [tracing](https://docs.rs/tracing/latest/tracing/) framework and
    [ATrace bindings for Rust](https://cs.android.com/android/platform/superproject/main/+/main:system/extras/libatrace_rust/).
*   `aidl` is an example AIDL interface with automatically inserted
    [ATrace](https://perfetto.dev/docs/data-sources/atrace) events.
*   `config` contains an example Perfetto config to capture a trace.
*   `rust_tracing_api_demo` is a showcase of the
    [tracing](https://docs.rs/tracing/latest/tracing/) crate API.

## Instrumenting a C++ service

The main resources to get started are the
[Perfetto SDK doc page](https://perfetto.dev/docs/instrumentation/tracing-sdk#getting-started)
and
[samples](https://cs.android.com/android/platform/superproject/main/+/main:external/perfetto/examples/sdk/README.md).
However in our case there are some differences to how we include headers and
link libraries.

To add tracing to a C++ service:

*   Add `sdv_tracing@cc_defaults` to the target: `cpp_service/Android.bp`
*   How to define tracing categories: `cpp_service/tracing_categories.(h|cpp)`
*   Initializing Perfetto and basic usage of track events:
    `cpp_service/client.cpp`

Perfetto headers have detailed comments on the methods and macros:

*   [perfetto/tracing/track_event.h](https://cs.android.com/android/platform/superproject/main/+/main:external/perfetto/include/perfetto/tracing/track_event.h)
*   [perfetto/tracing/tracing.h](https://cs.android.com/android/platform/superproject/main/+/main:external/perfetto/include/perfetto/tracing/tracing.h)

## Instrumenting a Rust service

For Rust we use the [tracing](https://docs.rs/tracing/latest/tracing/) crate to
emit [ATrace](https://perfetto.dev/docs/data-sources/atrace) events. The crate
provides instrumentation methods and macros that forward information to
subscribers. We use the subscriber from
[libatrace_rust](https://cs.android.com/android/platform/superproject/main/+/main:system/extras/libatrace_rust/).

To add tracing to your service:

*   Add the tracing default - `sdv_tracing@rust_defaults` like in
    `rust_service/Android.bp`
*   Initialize the subscriber - see `main()` in `rust_service/client.rs` or
    `server.rs`
*   Add tracepoints - `rust_service/client.rs` has basic usage examples and
    `rust_tracing_api_demo/tracing.rs` has a detailed walkthrough.

## Enabling tracing instrumentation for AIDL

To enable tracing, set the
[gen_trace property](https://source.android.com/docs/core/architecture/aidl/stable-aidl#defining-an-aidl-interface)
of `aidl_interface` to true. This will cause the code generator to insert
[ATrace](https://perfetto.dev/docs/data-sources/atrace) events with the `AIDL`
tag (in ATrace tags are used similarly to Perfetto categories). Perfetto
supports ATrace.

The calls will get annotated with events prefixed with `AIDL::language::class
name::method name::client|server`, for example
`AIDL::ndk::IService::doWork::server`.

Adding trace instrumentation is not supported in Rust at the moment.

## Running the sample and collecting a trace

To collect a trace you need to start a tracing session and pass a tracing
config.

We'll use the
[record_android_trace script](https://perfetto.dev/docs/quickstart/android-tracing#recording-a-trace-through-the-cmdline)
to record a trace because Perfetto UI doesn't support Cuttlefish well.

The example config file is located in `config/trace_cfg.pbtx` and sets up data
sources from the sample apps and some system events. It is intended to be a
reasonable starting point. For more information read the
[Trace configuration](https://perfetto.dev/docs/concepts/config) page from
Perfetto documentation.

The sample apps use IPC Binder to communicate, so you'll only need one VM.

Rust and C++ server and client are run in the same way and are interchangeable -
you can use a C++ client with a Rust server and vice versa.

Use these binary names in the instrucitons:

*   C++: `/apex/com.android.sdv.sample.tracing/bin/sdv_server_cpp_tracing_sample`
    and `/apex/com.android.sdv.sample.tracing/bin/sdv_client_cpp_tracing_sample`
*   Rust: `sdv_server_rust_tracing_sample` and
    `/apex/com.android.sdv.sample.tracing/bin/sdv_client_rust_tracing_sample`
    *   Note that `sdv_server_rust_tracing_sample` is not in an APEX - this is
        due to AIDL Rust limitations that do not allow running services from
        product partition or product APEXes.

*Terminal 1:* run the VM and `adb root`:

```bash
cvd start
# Expect tons of logs finishing by "Virtual device booted successfully"
adb root
```

*Terminal 2:* open the first ADB shell and run the server:

```bash
adb shell /apex/com.android.sdv.sample.tracing/bin/sdv_server_cpp_tracing_sample
```

You can get the server output with logcat: `adb logcat` (or `adb logcat -v
color` to get colorful output).

*Terminal 3:* open ADB shell on the first VM and run the client:

```bash
adb shell /apex/com.android.sdv.sample.tracing/bin/sdv_client_cpp_tracing_sample
```

The client will send requests to the server in a loop for 10 seconds. You can
get the client output with logcat.

*Terminal 4:* collect the trace from the server:

```bash
external/perfetto/tools/record_android_trace --config system/software_defined_vehicle/samples/tracing/config/trace_cfg.pbtx
```

After the trace is collected the tool will open a browser window with the trace.

Helpful arguments:

*   `-s SERIAL` to use the device with given serial, e.g. `-s 0.0.0.0:6520`.
*   `-n, --no-open` to not open the browser after the tracing session.
*   `--no-open-browser` would make a URL to serve the trace but won't open the
    browser. It is useful for remote sessions.
*   `-o <path>` to set the output file path.
