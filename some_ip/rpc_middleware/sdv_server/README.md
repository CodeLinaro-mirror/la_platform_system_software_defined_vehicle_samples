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

Sample of an external SOME/IP service communicating with and SDV service using RPC calls. The SOME/IP service is the client in this case.

## Build

The sample is built and deployed as a dependency of a default SDV image.

### Middleware generation

See samples/vsidl/implementation_example/README.md to generate Middleware code.

This sample depends on SOME/IP Vehicle Catalog definitions:
`SdvHelloService` from `samples/some_ip/catalog/rpc_sample/hello_service.vsidl`
`SdvHelloInterface` from `samples/some_ip/catalog/rpc_sample/hello_rpc.vsidl`

SOME/IP translation logic depends on the mapping in:

`samples/some_ip/catalog/rpc_sample/hello_service_sdv_someip.vsidl`

## Usage

Sample demonstrates an SDV RPC server communicating with a SOME/IP RPC client. It can be tested together with a sample service that uses vSomeIp library.

### Prerequisites

Start an SDV instance, with SOME/IP stack and broker enabled:

```bash
cvd create --extra_kernel_cmdline="androidboot.sdv.someip.enable=true"
```

Start an SDV instance, with SOME/IP stack and broker enabled:

```bash
cvd create --extra_kernel_cmdline="androidboot.sdv.someip.enable=true"
```

See `samples/virtual_ecu/src/samples/sdv_hello/README.md` for instructions to start SOME/IP client. This should be run after the SDV server is started.

Next, make sure that agents that support SOME/IP integration are running:

*  `sdv_someip_stack_agent` - SOME/IP stack implementation
*  `sdv_someip_broker_agent` - SOME/IP SD broker agent
*  `rpcagent` - RPC agent
*  `sdv_sd_agent` - SD agent

**_Note_** Make sure that network is properly configured. Following setup is expected when running on Cuttlefish:

*  In the SDV VM the `eth1` interface should have IPv4 address `192.168.98.x` and output of `ip route` should contain `224.0.0.0/4 dev eth1 scope link`.
*  On the host the `cvd-ebr` interface should have IPv4 address `192.168.98.1` and output of `ip route` should contain `224.0.0.0/4 dev cvd-ebr scope link`.

### Start sample

Run sample from adb shell ('adb root' required):

```
sdv_service_bundle start local-vm:com.sdv.google.sample.someip.SdvHelloService/default
```

Next, Run the SOME/IP client by following the instructions in `samples/virtual_ecu/src/samples/sdv_hello/README.md`.
Then, observe results in logcat output by running:

```
logcat | grep someip_rpc_sdv_server
```

The output should resemble the following:

```
09-09 13:12:57.481   915   923 I com_sdv_google_sample_someip_SdvHelloService_default: someip_rpc_sdv_server: SdvHello producer service bundle started.
09-09 13:13:10.974   915   923 I com_sdv_google_sample_someip_SdvHelloService_default: someip_rpc_sdv_server: Received request for SayHello method from Bundle SomeIpBroker. Request: SOME IP service
```

On the SOME/IP client side, you should see the following logs:

```
Received RPC response: |SDV Hello SOME IP service|
```

## SOME/IP

This sample intentionally doesn't contain any SOME/IP specific logic. The SOME/IP Broker handles the serialization/deserialization from SDV to SOME/IP format. It uses SOME/IP stack agent through  `ISomeIpStack` interface to send messages over SOME/IP.

For services offered by SDV, the broker registers and offers an equivalent service in SOME/IP, using the `ISomeIpStack` APIs. It also registers a method handlers for the methods offered by the SDV services. Upon receiving a RPC request from a SOME?IP service, the broker converts it to SDV format and calls the method on SDV side before returning the appropriate response to the SOME/IP client.
