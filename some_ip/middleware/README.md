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

# Middleware SOME/IP sample

Sample of an SDV service that communicates with an external SOME/IP service.

## Build

The sample is built and deployed as a dependency of a default SDV image. The
SOME/IP counterpart can be found under
`samples/some_ip/virtual_ecu/src/samples/tire_pressure` with instructions on how
to build and run.

### Middleware generation

See samples/vsidl/implementation_example/README.md to generate
Middleware code.

This sample depends on SOME/IP Vehicle Catalog definitions: `RearTireService`
from `samples/some_ip/catalog/sample/rear_tire_system.vsidl`

SOME/IP translation logic depends on the mapping in:

`samples/some_ip/catalog/sample/rear_tire_system1_sdv_someip.vsidl`
`samples/some_ip/catalog/sample/rear_tire_system2_sdv_someip.vsidl`
`samples/some_ip/catalog/sample/rear_tire_system_someip.vsidl`

## Usage

Sample demonstrates a SOME/IP DT publisher and subscriber communicating with a
SOME/IP subscriber and publisher. It can be tested together with a sample
service that uses vSomeIp library.

### Prerequisites

See `samples/some_ip/virtual_ecu/src/samples/tire_pressure/README.md` for
instructions to start SOME/IP server first.

Next, make sure that agents that support SOME/IP integration are running (check
with `ps -A` in `adb shell`):

*   `sdv_someip_stack_agent` - SOME/IP stack implementation.
*   `sdv_someip_broker_agent_comms` - SOME/IP SD broker agent
*   `dt_agent` - Data Tunnel agent

***Note*** Make sure that network is properly configured. Following setup is
expected when running on Cuttlefish:

-   In the SDV VM the `eth1` interface should have IPv4 address `192.168.98.x`
    and output of `ip route` should contain `224.0.0.0/4 dev eth1 scope link`.
-   On the host the `cvd-ebr` interface should have IPv4 address `192.168.98.1`
    and output of `ip route` should contain `224.0.0.0/4 dev cvd-ebr scope
    link`. (If the latter isn't the case yet, `sudo ip route add 224.0.0.0/4 dev
    cvd-ebr scope link` can help.)

### Start sample

Launch an SDV image with SOME/IP broker, stack agents enabled. To do this
locally, if you haven't already:

```bash
cvd create --extra_kernel_cmdline="androidboot.sdv.someip.enable=true"
```

Restart `adbd` with root permissions, if you haven't already:

```
adb root
```

Run sample from `adb shell`:

```
adb shell sdv_service_bundle start local-vm:com.sdv.google.sample.someip.RearTireService/instance1
```

Observe results in `logcat` output in another shell by running:

```
logcat | grep middleware_someip
```

The output should resemble the following:

```
09-09 10:24:47.639   889   897 I com_sdv_google_sample_someip_RearTireService_instance1: middleware_someip_sample: Warning! Tire Pressure too low 15 ⚠
09-09 10:24:47.639   889   897 I com_sdv_google_sample_someip_RearTireService_instance1: middleware_someip_sample: Warning! Tire Pressure too low 24 ⚠
09-09 10:24:47.639   889   897 I com_sdv_google_sample_someip_RearTireService_instance1: middleware_someip_sample: Tire Pressure is good 28 🟢
09-09 10:24:47.639   889   897 I com_sdv_google_sample_someip_RearTireService_instance1: middleware_someip_sample: Tire Pressure is good 31 🟢
```

## SOME/IP

This sample intentionally doesn't contain any SOME/IP specific logic. The
SOME/IP Broker handles the serialization/deserialization from SDV to SOME/IP
format. It uses SOME/IP stack agent through `ISomeIpStack` interface to send
messages, publish, and subscribe over SOME/IP.

*   For topics published by external SOME/IP ECU, the broker registers an
    equivalent topic in Data Tunnel, subscribes to the external SOME/IP event
    and publishes it to Data Tunnel upon receiving a value, after converting
    from SOME/IP format to SDV (currently Protobuf) format.
*   For topics published by SDV services, the broker offers an equivalent event
    over SOME/IP, subscribes to the DT topic and notifies SOME/IP subscribers
    upon receiving a value, after converting from SDV (currently Protobuf) to
    SOME/IP format.
