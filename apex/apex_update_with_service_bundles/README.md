<!-- Copyright 2024 Google LLC -->

# CUJ-APEX-008/009: APEX/VSIDL Update Demonstration sample

The sample demonstrates the update of the APEXes
`com.sdv.google.sample.apex.provider` and `com.sdv.google.sample.apex.consumer`
which hold Service Bundles generated from VSIDL.

## First-time boot

### Build image and start VM

```bash
m installclean && m
cvd create
adb wait-for-device && adb root
adb shell setprop persist.log.tag D
adb reboot
adb wait-for-device && adb root
```

### Verify traffic between APEXes

Verify that Provider and Consumer instances are running:

```
# Expects two lines with "Provider:sample-provider-v1" and "Consumer:sample-consumer-v1"

adb shell ps -A | grep "Provider\|Consumer"
```

Verify that RPC server is serving data as expected:

```bash
# Expects one line containing 'Provider serving pressure value 992'.

adb logcat -d | grep "Provider serving pressure value"
```

Verify that DT publisher is publishing data as expected:

```bash
# Expects many lines containing 'Provider publishing pressure value 42'.

adb logcat -d | grep "Provider publishing pressure value"
```

Verify that RPC client is receiving the expected data:

```bash
# Expects one line containing 'Consumer consuming tire pressure data: 992'.

adb logcat -d | grep "Consumer consuming tire pressure data"
```

Verify that DT subscriber is reading the expected data:

```bash
# Expects many lines containing 'Consumer reading subscribed data: [TirePressure { pressure: 42'.

adb logcat -d | grep "Consumer reading subscribed data"
```

## Update of data provider APEX

### Download the later versioned data provider APEX

If you have access to the code, do

1. Build the APEX by `m com.sdv.google.sample.apex.provider.v2`

1. Find the APEX file in
    `$OUT/product/apex/com.sdv.google.sample.apex.provider.v2.apex`

If you don't have access to the code, do

1. Find the ID of the last known good build (LKGB) in ab/git_main-swcar-dev.

1. Find "com.sdv.google.sample.apex.provider.v2.apex" in its artifacts list
    (replace [BUILD_ID] with real ID):
    "<https://android-build.corp.google.com/build_explorer/artifacts_list/[BUILD_ID]/sdv_core_cf-next-userdebug/latest/>"
    and download it.

1. Copy the downloaded APEX file to the host machine of the VM via `scp`, e.g.
    `scp /path/to/downloaded/apex/file
    username@cloudtop_hostname:/path/to/host/destination`.

### Stage the later versioned data provider APEX

```bash
adb shell mkdir -p /data/mydir/

# Replace the '/path/to/com.sdv.google.sample.apex.provider.v2.apex' with real path of `com.sdv.google.sample.apex.provider.v2.apex` in host machine
adb push /path/to/com.sdv.google.sample.apex.provider.v2.apex /data/mydir/

adb shell /apex/com.sdv.google.sample.update_manager.client/bin/sdv_update_manager_client prepare service-bundle --boot_attempts 2 --apex_path /data/mydir/com.sdv.google.sample.apex.provider.v2.apex

adb shell /apex/com.sdv.google.sample.update_manager.client/bin/sdv_update_manager_client activate
```

### Reboot and verify updated traffic between APEXes

```bash
adb reboot
adb wait-for-device && adb root
```

```bash
adb shell ls /apex
```

If APEX has been updated, the output should contain
"com.sdv.google.sample.apex.provider@2" but not
"com.sdv.google.sample.apex.provider@1".

Verify that Provider and Consumer instances are running:

```
# Expects two lines with "Provider:sample-provider-v2" and "Consumer:sample-consumer-v1"

adb shell ps -A | grep "Provider\|Consumer"
```

Verify that RPC server is serving the updated data:

```bash
# Expects one line containing 'Provider serving pressure value 992 and new field value 1'.

adb logcat -d | grep "Provider serving pressure value"
```

Verify that DT publisher is publishing the updated data:

```bash
# Expects many lines containing 'Provider publishing pressure value 42 and new field value 1'.

adb logcat -d | grep "Provider publishing pressure value"
```

Verify that RPC client is receiving the expected data:

```bash
# Expects one line containing 'Consumer consuming tire pressure data: 992'.

adb logcat -d | grep "Consumer consuming tire pressure data"
```

Verify that DT subscriber is reading the expected data:

```bash
# Expects many lines containing 'Consumer reading subscribed data: [TirePressure { pressure: 42'.

adb logcat -d | grep "Consumer reading subscribed data"
```

### Commit the update and verify again

```bash
adb shell /apex/com.sdv.google.sample.update_manager.client/bin/sdv_update_manager_client commit
```

Repeat the traffic verification step (including reboot) again.

## Update of data consumer APEX

### Download the later versioned data consumer APEX

If you have access to the code, do

1. Build the APEX by `m com.sdv.google.sample.apex.consumer.v2`

1. Find the APEX file in
    `$OUT/product/apex/com.sdv.google.sample.apex.consumer.v2.apex`.

If you don't have access to the code, do

1. Find the ID of the last known good build (LKGB) in ab/git_main-swcar-dev.

1. Find "com.sdv.google.sample.apex.consumer.v2.apex" in its artifacts list
    (replace [BUILD_ID] with real ID):
    "<https://android-build.corp.google.com/build_explorer/artifacts_list/[BUILD_ID]/sdv_core_cf-next-userdebug/latest/>"
    and download it.

1. Copy the downloaded APEX file to the host machine of the VM via `scp`, e.g.
    `scp /path/to/downloaded/apex/file
    username@cloudtop_hostname:/path/to/host/destination`.

### Stage the later versioned data consumer APEX

```bash
# Replace the '/path/to/com.sdv.google.sample.apex.consumer.v2.apex' with real path of `com.sdv.google.sample.apex.consumer.v2.apex` in host machine
adb push /path/to/com.sdv.google.sample.apex.consumer.v2.apex /data/mydir/

adb shell /apex/com.sdv.google.sample.update_manager.client/bin/sdv_update_manager_client prepare service-bundle --boot_attempts 2 --apex_path /data/mydir/com.sdv.google.sample.apex.consumer.v2.apex

adb shell /apex/com.sdv.google.sample.update_manager.client/bin/sdv_update_manager_client activate
```

### Reboot and verify updated traffic between APEXes

```bash
adb reboot
adb wait-for-device && adb root
```

```bash
adb shell ls /apex
```

If APEX has been updated, the output should contain
"com.sdv.google.sample.apex.consumer@2" but not
"com.sdv.google.sample.apex.consumer@1".

Verify that Provider and Consumer instances are running:

```
# Expects two lines with "Provider:sample-provider-v2" and "Consumer:sample-consumer-v1"

adb shell ps -A | grep "Provider\|Consumer"
```

Verify that RPC server is serving the updated data:

```bash
# Expects one line containing 'Provider serving pressure value 992 and new field value 1'.

adb logcat -d | grep "Provider serving pressure value"
```

Verify that DT publisher is publishing the updated data:

```bash
# Expects many lines containing 'Provider publishing pressure value 42 and new field value 1'.

adb logcat -d | grep "Provider publishing pressure value"
```

Verify that RPC client is receiving the updated data:

```bash
# Expects one line containing 'Consumer consuming tire pressure data: 992 and new response field data: 1'.

adb logcat -d | grep "Consumer consuming tire pressure data"
```

Verify that DT subscriber is reading the updated data:

```bash
# Expects many lines containing 'Consumer reading subscribed data: [TirePressureV2 { pressure: 42, new_topic_field: 1'.

adb logcat -d | grep "Consumer reading subscribed data"
```

### Commit the update and verify again

```bash
adb shell /apex/com.sdv.google.sample.update_manager.client/bin/sdv_update_manager_client commit
```

Repeat the traffic verification step (including reboot) again.
