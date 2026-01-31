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

# RPC Middleware SOME/IP sample

Sample of an SDV service that communicates with an external SOME/IP service
using RPC calls. The SDV service is the client in this case.

## Build

The sample is built and deployed as a dependency of a default SDV image. A
sample server can be found under `samples/virtual_ecu/src/samples/hello` with
instructions on how to build and run.

### Middleware generation

See samples/vsidl/implementation_example/README.md to generate
Middleware code.

This sample depends on SOME/IP Vehicle Catalog definitions: `HelloServiceClient`
from `samples/some_ip/catalog/rpc_sample/hello_service.vsidl`
`HelloInterface` from
`samples/some_ip/catalog/rpc_sample/hello_rpc.vsidl`

SOME/IP translation logic depends on the mapping in:

`samples/some_ip/catalog/rpc_sample/hello_service_someip.vsidl`

## Usage

Sample demonstrates a SOME/IP RPC server communicating with a SOME/IP RPC
client. It can be tested together with a sample service that uses vSomeIp
library.

### Prerequisites

First, start an SDV instance, with SOME/IP stack and broker enabled:

```bash
cvd create --extra_kernel_cmdline="androidboot.sdv.someip.enable=true"
```

See `samples/virtual_ecu/src/samples/hello/README.md` for instructions to start
SOME/IP server.

Next, make sure that agents that support SOME/IP integration are running:

*   `sdv_someip_stack_agent` - SOME/IP stack implementation
*   `sdv_someip_broker_agent` - SOME/IP SD broker agent
*   `rpcagent` - RPC agent
*   `sdv_sd_agent` - SD agent

***Note*** Make sure that network is properly configured. Following setup is
expected when running on Cuttlefish:

*   In the SDV VM the `eth1` interface should have IPv4 address `192.168.98.x`
    and output of `ip route` should contain `224.0.0.0/4 dev eth1 scope link`.
*   On the host the `cvd-ebr` interface should have IPv4 address `192.168.98.1`
    and output of `ip route` should contain `224.0.0.0/4 dev cvd-ebr scope
    link`.

### Start sample

Restart `adbd` with root permissions, if you haven't already:

```
adb root
```

Run sample from adb shell:

```
sdv_service_bundle start local-vm:com.sdv.google.sample.someip.HelloService/default
```

Observe results in logcat output by running:

```
logcat | grep someip_rpc_someip_server
```

The output should resemble the following:

```
09-10 09:36:06.754   903   911 I com_sdv_google_sample_someip_HelloService_default: someip_rpc_someip_server: Hello consumer service bundle started.
09-10 09:36:06.822   903   911 I com_sdv_google_sample_someip_HelloService_default: someip_rpc_someip_server: Responses fetched from hello service supplier service bundle: 1st: "Hello SDV Application", 2nd: ....
```

## SOME/IP

This sample intentionally doesn't contain any SOME/IP specific logic. The
SOME/IP Broker handles the serialization/deserialization from SDV to SOME/IP
format. It uses SOME/IP stack agent through `ISomeIpStack` interface to send
messages over SOME/IP.

For services offered by external SOME/IP ECU, the broker registers an equivalent
server in RPC and SD, and registers method handlers for the methods offered by
the external SOME/IP service. Upon receiving a RPC request, the broker converts
it to SOME/IP format and calls the method on SOME/IP side before returning the
appropriate response to the SDV client.
