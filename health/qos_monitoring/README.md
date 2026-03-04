# Qos monitoring sample

## TODO(tmot) finalize readme, once sample is complete

Apex skeleton configuration generated with:

```bash
m vsidlc
cd ${ANDROID_BUILD_TOP}/system/software_defined_vehicle/samples/health/qos_monitoring
vsidlc --apex -c catalog -d ../../../health_monitor/catalog/ --purge --genrule -o .

```

To start bundle

```bash
sdv_service_bundle start my_vm:com.example.myapex.MyServiceBundle/default_instance
```
