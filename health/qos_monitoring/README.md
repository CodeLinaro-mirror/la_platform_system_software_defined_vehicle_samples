# Qos monitoring sample

## TODO(tmot) finalize readme, once sample is complete

Apex skeleton configuration generated with:

```bash
m vsidlc
cd ${ANDROID_BUILD_TOP}/system/software_defined_vehicle/samples/health/qos_monitoring
vsidlc --apex -c catalog -d ../../../health_monitor/catalog/ --purge --genrule -o .

```

Start subscriber first, to demonstrate that subscriber waits for publication, and does not report unhealthy qos before this.
To start bundle instances:

```bash
adb root
adb shell sdv_service_bundle start ignored:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredSubscriberBundle/instance1
adb shell sdv_service_bundle start ignored:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredPublisherBundle/instance1
```

To verify that some qos pubs are deregistered, and some previously healthy report violations, stop publishing bundle instance:

```bash
adb shell sdv_service_bundle stop ignored:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredPublisherBundle/instance1
```
