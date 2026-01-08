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

use rusqlite::{Error as RusqliteError, ErrorCode as RusqliteErrorCode};
use sdv_status_rs::{SdvStatus, SdvStatusCode};
use serde_json::Error as SerdeJsonError;

pub fn convert_rusqlite_error(err: RusqliteError) -> SdvStatus {
    match err {
        // Access the inner RusqliteError
        RusqliteError::QueryReturnedNoRows => SdvStatus::new(SdvStatusCode::NotFound),
        RusqliteError::SqliteFailure(sqlite_err, _) => {
            if sqlite_err.code == RusqliteErrorCode::ConstraintViolation {
                SdvStatus::new(SdvStatusCode::AlreadyExists)
            } else {
                SdvStatus::with_message(SdvStatusCode::Internal, format!("{err}"))
            }
        }
        _ => SdvStatus::with_message(SdvStatusCode::Internal, format!("{err}")),
    }
}

pub fn convert_serialization_error(err: SerdeJsonError) -> SdvStatus {
    SdvStatus::with_message(
        SdvStatusCode::Internal,
        format!("Failed to serialize/deserialize: {err:?}"),
    )
}
