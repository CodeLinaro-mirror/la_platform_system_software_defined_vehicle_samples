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

# Utilities

CUJs service bundle utility library.

The library does not contain any business logic, but rather provide utility
function.

## Catalog protobuf messages formatting

Adds `MessageFormatterExt` extension to log the catalog messages.

## Runtime configuration

Set of `get` functions providing runtime configuration for service bundles
performance and behavior testing.

Configurations are stored as system property and require an exact name of the
property to be fetched.
