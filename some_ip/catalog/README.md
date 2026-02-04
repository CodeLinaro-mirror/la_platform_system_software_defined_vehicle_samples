<!-- Copyright (C) 2026 The Android Open Source Project

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License. -->

# SDV middleware generation and implementation example for SOME/IP

The folder contains a sample Messages Catalog that includes SOME/IP mappings which introduces service bundles and the basic implementation for each of them. There are 2 sub-folders:

* The `sample` folder contains the VSIDL entry, proto definitions, and SOME/IP mapping necessary to launch the sample under the `samples/some_ip/middleware/`.
* The `integration_test` folder contains the VSIDL entry, proto definitions, and SOME/IP mapping necessary to launch the SOME/IP integration test under `some_ip/integration_test/`.

## Sample code generation

Middleware code is already generated and placed in generated/ folder. However, if you want to see that the code generation works,
run the following command in this folder:

```bash
vsidlc --catalog-path ./ --output-path ../
```

If you get an error that *vsidlc* is not found, build it first:

```bash
mm vsidlc
```
