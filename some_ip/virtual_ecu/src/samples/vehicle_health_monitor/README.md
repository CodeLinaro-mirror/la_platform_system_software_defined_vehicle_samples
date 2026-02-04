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

# Vehicle Health Monitor Sample service based on vsomeip

## Building the sample

```
m sdv_vsomeip_vehicle_health_monitor_sample
```

## Running the sample

*   Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/vehicle_health_monitor_sample.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_vehicle_health_monitor_sample"
```

**IMPORTANT**: Make sure you run the following command at least once on the host
before starting SDV VMs: `sudo ip route add 224.0.0.0/4 dev cvd-ebr scope link`

## Health Monitor Service Description

A service that subscribes to a single event `VmHealth` on SDV side.

ID     | Instance | Type     | Port
:----: | :------: | :------: | :--:
0x4400 | 0x1000   | Reliable | 4400

### Structs

The definition of the `VmHealth` topic used can be found under
`health_monitor/catalog/health_topic.proto`

The associated SOME/IP mapping can be found under
`samples/some_ip/catalog/health/health_monitor_sdv_someip.vsidl`
