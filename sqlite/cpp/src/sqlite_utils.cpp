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

#include "sqlite_utils.h"

#include <sdv/logging.h>

namespace android::sdv::samples::sqlite {

void logSqliteError(int sqliteError, const char* message) {
    LOG(ERROR) << message << ": " << sqlite3_errstr(sqliteError);
}

ScopedSQLiteStatement::ScopedSQLiteStatement() {}
ScopedSQLiteStatement::ScopedSQLiteStatement(sqlite3_stmt* statement) : mStatement(statement) {}

ScopedSQLiteStatement::ScopedSQLiteStatement(ScopedSQLiteStatement&& other) :
      mStatement(other.mStatement) {
    other.mStatement = nullptr;
}
ScopedSQLiteStatement& ScopedSQLiteStatement::operator=(ScopedSQLiteStatement&& other) {
    this->mStatement = other.mStatement;
    other.mStatement = nullptr;
    return *this;
}

ScopedSQLiteStatement::~ScopedSQLiteStatement() {
    // Invoking sqlite3_finalize() on a nullptr is a harmless no-op.
    int kFinalizeResult = sqlite3_finalize(mStatement);
    if (kFinalizeResult != SQLITE_OK) {
        logSqliteError(kFinalizeResult, "Failed to finalize statement");
    }
    mStatement = nullptr;
}

sqlite3_stmt* ScopedSQLiteStatement::get() const {
    return mStatement;
}

}  // namespace android::sdv::samples::sqlite
