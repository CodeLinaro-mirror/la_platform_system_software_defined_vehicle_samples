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

// A basic UserRepository sample struct for creating and listing users stored in an SQLite
// database.

#pragma once

#include <sqlite3.h>

#include <memory>
#include <string>
#include <vector>

namespace android::sdv::samples::sqlite {

class UserRepository {
public:
    struct User {
        int id;
        std::string name;
    };

    static std::unique_ptr<UserRepository> createUserRepository(sqlite3* db);

    bool addUser(const User& user);

    bool listUsers(std::vector<User>& users);

private:
    explicit UserRepository(sqlite3* db);

    // not owned by this object, must be valid throughout the lifetime of this object.
    sqlite3* const mDb;
};
}  // namespace android::sdv::samples::sqlite
