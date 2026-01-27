// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

//! Common logic for QoS scheduling performance testing.

use log::info;
use std::hint::black_box;
use std::thread;
use std::time::{Duration, Instant};

/// Runs a scheduling performance test.
/// Spawns 10 threads, each increments a counter for 10 seconds.
/// Returns the total number of thousands of iterations performed across all threads.
pub fn run_scheduling_performance_test() -> i32 {
    let num_threads = 10;
    let duration = Duration::from_secs(10);
    let mut handles = Vec::with_capacity(num_threads);

    info!("Starting scheduling performance test with {} threads for {:?}", num_threads, duration);

    for _i in 0..num_threads {
        handles.push(thread::spawn(move || {
            let start = Instant::now();
            let mut thousands_count = 0;
            loop {
                // Inner loop of 1000 iterations to minimize deadline check overhead
                for _ in 0..1000 {
                    black_box(thousands_count); // Dummy work
                }
                thousands_count += 1;

                if start.elapsed() >= duration {
                    break;
                }
            }
            thousands_count
        }));
    }

    let mut total_thousands = 0;
    for handle in handles {
        match handle.join() {
            Ok(count) => total_thousands += count,
            Err(e) => {
                log::error!("Thread panicked: {:?}", e);
            }
        }
    }

    info!("Total scheduling performance test result: {} units", total_thousands);
    total_thousands
}
