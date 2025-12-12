<!-- Copyright 2024 Google LLC -->

# SDV C++ gRPC Integration Test with Middleware

This sample C++ gRPCio client is meant to check the compatibility with services
using Middleware.

To run the test manually:

## Build the SDV VM

Setup the environment and build the SDV VM.

```bash
export OUT_DIR=out_sdv
source build/envsetup.sh
lunch sdv_core_cf-trunk_staging-userdebug
m
```

## Run SDV VM

```bash
sdv-cf create --instance_name=instance1
```

Ensure that samples are executed in root mode in this VM by executing:

```bash
adb -s 0.0.0.0:6520 root
```

## Launch UserPreferences C++ client

Note that UserPreferences server is part of pre-installed APEX and is launched
by default.

```bash
adb -s 0.0.0.0:6520 shell sdv_user_preferences_client_cpp
```

## Check the logs

For server:

```bash
adb -s 0.0.0.0:6520 logcat | grep "sdv_user_preferences:"
# Expect messages like:
I sdv_user_preferences_service_stable::admin_service_impl: Successfully added user: User { id: 1, flags: 1 }
I sdv_user_preferences_service_stable::admin_service_impl: User 1 was successfully deleted
```

For client:

```bash
adb -s 0.0.0.0:6520 logcat | grep "sdv_user_preferences_client_cpp:"
# Expect messages like:
I sdv_user_preferences_client_cpp: User created successfully
I sdv_user_preferences_client_cpp: User deleted successfully
```
