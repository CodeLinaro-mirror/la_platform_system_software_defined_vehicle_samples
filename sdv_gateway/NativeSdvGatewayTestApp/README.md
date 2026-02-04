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

# Native SDV Gateway on IVI Test App Sample

The Native Test App on IVI that communicates with the SDV world via the SDV
Gateway by using the SDV Gateway Client Library's C API.

The Native Test App will exit after a period of time without any user
interaction. At a high level a the instructions do the steps:

1.  Start a gRCP server and Data Tunnel publisher on the SDV VM
2.  Start the Native Test App. It will
    *   subscribe to the SDV publication and read messages as they become
        available.
    *   create a publication and publish messages to it.
    *   connect to the SDV RPC server and read a message from it.
    *   create a RPC server and respond to requests from other clients.
3.  Start a gRCP client and Data Tunnel subscriber on the SDV VM. The two
    applications connect to the Native Test App.

## Build the SDV VM

Setup the environment and build the SDV VM.

```bash
export OUT_DIR=out_sdv
source build/envsetup.sh
lunch sdv_core_cf-trunk_staging-userdebug
m
```

To make things easier for later steps, you can open additional terminals and set
up the environment for the SDV VM in them (no need to rerun `m` for these).

## Build the IVI VM

Setup the environment and build the IVI VM in another terminal (T2).

```bash
export OUT_DIR=out_ivi
source build/envsetup.sh
lunch sdv_ivi_cf-trunk_staging-userdebug
m
```

## Run the SDV VM

```bash
cvd create -base_instance_num=1 --config=sdv_core_instance1
```

Expect some output finishing with `VIRTUAL_DEVICE_BOOT_COMPLETED` to know that
the VM is ready to be used.

In this way, the VM is started with TLS enabled for RPC using a pre-provisioned
vvmtruststore (i.e., in locked, secure mode).

Make sure that the companion IVI VM is also started in locked mode so that the
communication can happen.

### Alternatively: Run the SDV VM in unlocked SDV boot mode with insecure (TLS disabled) RPC

Alternatively, the SDV VM can be started in Boot Mode unlocked by using:

```bash
cvd create -base_instance_num=1 --config=sdv_core_instance1 --extra_kernel_cmdline='androidboot.sdv.boot_mode=unlocked'
```

## Run the IVI VM in an IVI terminal

```bash
cvd create -base_instance_num=2 --config=sdv_ivi_instance2
```

Notice that RPC communication is done without TLS (i.e., in insecure mode).

In this way, the VM is started with TLS enabled for RPC using a pre-provisioned
vvmtruststore (i.e., in locked, secure mode).

Make sure that the companion IVI VM is also started in locked mode so that the
communication can happen.

### Alternatively: Run the IVI VM in unlocked SDV boot mode with insecure (TLS disabled) RPC

Alternatively, the IVI VM can be started in Boot Mode unlocked by using:

```bash
cvd create -base_instance_num=2 --config=sdv_ivi_instance2 --extra_kernel_cmdline='androidboot.sdv.boot_mode=unlocked'
```

## Launch the SDV Data Tunnel publisher and gRPC server

Restart `adbd` with root permissions, so it can start the servers installed to
the `/vendor` partition:

```bash
adb -s 0.0.0.0:6520 root
```

Run the Cluster gRPC servers in a separate SDV terminal. The Native Test App
will later connect to it.

```bash
adb -s 0.0.0.0:6520 shell sdv_mw_cluster_server
```

Run the Data Tunnel publisher in a separate SDV terminal. The Native Test App
will later subscribe to one of its publications.

```bash
adb -s 0.0.0.0:6520 shell sdv_dt_mw_publisher_rs
```

## Launch the Native Test App

```bash
adb -s 0.0.0.0:6521 root
```

```bash
adb -s 0.0.0.0:6521 shell native_sdv_gateway_test_app
```

The Native Test App will output messages similar to below both in stdout and in
the logcat logs.

```
12-18 15:43:21.074  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_new completed successfully
12-18 15:43:21.075  4702  4702 D libsdv_dt_core: Creating Channel from pipes 10, 11
12-18 15:43:21.075  4702  4702 I libsdvgatewayclient: std::make_optional<RpcCredentialsConfig>()
12-18 15:43:21.075  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_initComms completed successfully
12-18 15:43:21.075  4702  4707 I libsdvgatewayclient: loopNotificationDispatcher started
12-18 15:43:21.076  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_fetchServiceUnitsByType completed successfully
12-18 15:43:21.076  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:366 Listen for Service Unit Changes for TirePressure
12-18 15:43:21.076  4702  4702 I libsdvgatewayclient: registerServiceUnitChangeListenerByType android.sdv.samples.gateway DtPublisher TirePressure
12-18 15:43:21.076  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_registerListenerForServiceUnitChangeByType completed successfully
12-18 15:43:21.076  4702  4702 I libsdvgatewayclient: createRpcCredentials rootCertsPem: 0
12-18 15:43:21.076  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_rpcCredentials completed successfully
12-18 15:43:21.078  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:414 Created Sunroof gRPC server listening on port: 34547
12-18 15:43:21.079  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_registerRpcServer completed successfully
12-18 15:43:21.081  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_createPublication completed successfully
12-18 15:43:21.081  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:568 createdPublication { publicationId: 1, messageSizeBytes: 64, messageCount: 16 }
12-18 15:43:21.081  4702  4721 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:523 Publisher thread started
12-18 15:43:24.081  4702  4721 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_publishMessages completed successfully
```

## Launch the SDV Data Tunnel subscriber and gRPC client

Directly after the Native Test App started run the SDV Data Tunnel subscriber
and gRPC client in two separate terminals. The Sunroof client is used in
insecure mode because it uses hard-coded certificates:

```bash
adb -s 0.0.0.0:6520 shell sdv_mw_sunroof_client
```

```bash
adb -s 0.0.0.0:6520 shell sdv_dt_mw_subscriber_rs
```

Once the DT Publisher is registered and starts publishing mesasges, Native Test
will start outputing logs as belows:

```
12-18 15:43:38.820  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:762 ServiceUnit Registered
12-18 15:43:38.820  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:579 subscribeWithServiceUnitDefinition
12-18 15:43:38.897  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_subscribeToPublicationByName completed successfully
12-18 15:43:38.897  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:717 subscribedTo{ publicationId: 2, messageSizeBytes: 64, messageCount: 16 }
12-18 15:43:38.897  4702  4702 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:645 Got app metadata of size: 383
12-18 15:43:39.083  4702  4721 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_publishMessages completed successfully
12-18 15:43:42.083  4702  4721 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:798 ASDVGateway_Client_publishMessages completed successfully
12-18 15:43:44.822  4702  4709 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:787 Read data tunnel message: pressure: 43
12-18 15:43:44.822  4702  4709 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:787 location: FRONT_RIGHT
12-18 15:43:44.822  4702  4709 I native_sdv_gateway_test_app: NativeSdvGatewayTestApp.cpp:787 from publicationId: 2
```

## Running as a service

Starting the native_sdv_gateway_test_app as a initrc service, allows the process
to start with a specified AID (Android UID) and allows for granular SELinux
rules for controlling the access to the SDV Gateway service.

After the following steps, the service can be started by the following command:

```sh
adb -s 0.0.0.0:6521 root
adb -s 0.0.0.0:6521 shell start native_sdv_gateway_test_app
```

The output of the service is not printed in the console but can be retrieved
using logcat (e.g. filtered by process id).

## Create (or choose) the AID (Android UID)

You need to pick an AID for running the service. We will use `vendor_sdv_sample`
as the AID in this example.

> Note: No native service should use the AID reserved for Android Apps. An AID
> in the reserved range for vendor services must be used here.

## Add service to init.rc

Add the following lines to a suitable `init.rc`.

```shell
service native_sdv_gateway_test_app /vendor/bin/native_sdv_gateway_test_app
    class core
    disabled
    user vendor_sdv_sample
    group inet # Running as inet group is necessary for setprocnetwork.
    oneshot
```

> Note:
>
> *   We set the service as `disabled` and `oneshot` since we want to run it
>     manually. It can be changed for other services as required. The service
>     should be started after `sdv_gateway` and related services.
> *   `inet` is required in the group list so the service can setup its default
>     network interface for RPC calls.

## Create SELinux context for the service

```selinux
type native_sdv_gateway_test_app, domain;
type native_sdv_gateway_test_app_exec, exec_type, file_type, vendor_file_type;

init_daemon_domain(native_sdv_gateway_test_app)
net_domain(native_sdv_gateway_test_app)

typeattribute native_sdv_gateway_test_app sdv_gateway_client;
```

> Note:
>
> *   `init_daemon_domain` is for allowing starting the service from initrc.
> *   `net_domain` grants various SELinux permissions allowing the service
>     communicating across SDV VMs.

And the following line to `file_contexts`:

```selinux
/vendor/bin/native_sdv_gateway_test_app      u:object_r:native_sdv_gateway_test_app_exec:s0
```

> Note: The above line grants all SELinux policy required for SdvGateway client
> functions.
