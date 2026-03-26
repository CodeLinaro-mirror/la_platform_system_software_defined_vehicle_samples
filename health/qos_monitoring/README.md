# QoS Monitoring and Implicit Registration for Heartbeat Aliveness Monitoring Sample

This directory contains a sample showcasing:

1. How to QoS monitor messages sent between two service bundle instances.
2. How to configure a service bundle instance to be implicitly registered for heartbeat monitoring upon startup.

## Detailed Description

### QoS Monitoring Flow

The publishing and subscribing bundles reside in the same APEX. The publisher registers three publications across three different topics. Two of the publications use the same message type, demonstrating that a bundle instance can register multiple topics for the same message type.

Each of the three publications is QoS monitored. Both messages used in the communication contain a timestamp field. It is the responsibility of a publisher in a QoS-monitored communication to send such a timestamp in addition to the data of interest.

Out of the three publications, one is published with a low frequency, leading to a QoS frequency violation. See `config/health.textproto` for the expected frequencies of the monitored messages. The other two publications are configured to send messages with frequencies higher than the minimum allowed by the QoS monitoring configuration.

On the subscribing bundle instance (hereafter referred to as the **subscriber**) side, all three publications sent by the publishing bundle instance are monitored. When the subscriber detects that a QoS-monitored topic of interest is available, it registers QoS heartbeat topics. The timing of this QoS heartbeat registration is important: it should always occur when the QoS-monitored topic is available. The QoS heartbeat topics registered by the subscriber match the topics specified in `config/health.textproto`.

Next, whenever the subscriber receives messages on the QoS-monitored topics, it is responsible for publishing a QoS heartbeat. The QoS heartbeat should contain the time the message was created (available as a field in the monitored message) and the time the message was received. For one of the QoS heartbeat topics, the subscriber introduces an artificial delay to demonstrate that the Health Monitor agent correctly detects latency violations.

### Implicit Registration for Heartbeat Aliveness Monitoring Flow

The subscriber bundle instance, independent of QoS monitoring, also creates a publisher for aliveness heartbeats (`ServiceHeartbeat`) and publishes heartbeats periodically. The topic chosen for these heartbeats does not matter, as the Health Monitor agent discovers any publications of this type automatically. However, it is important that the bundle instance's health configuration contains an entry signaling the Health Monitor agent that the instance should be monitored for aliveness via heartbeats. Again, see `config/health.textproto` and its linkage in the APEX's service bundle manifest file.

If a bundle opts for implicit aliveness monitoring heartbeats, it should create a heartbeat publisher and begin publishing at the required frequency as soon as the bundle instance's `on_start()` is triggered. This should be done asynchronously to avoid blocking other critical business logic the bundle may need to execute.

## Running the Sample

**Prerequisite:**

```bash
adb root
```

**Steps:**

1. **Start the subscribing service bundle** through the orchestrator by sending a custom mode (using the `orch_custom_mode_sample` test helper tool). Note that the subscribing bundle instance declares an orchestration configuration, `config/sub_orch_config.textproto`, to be started when a certain custom mode value is set.

   ```bash
   adb shell orch_custom_mode_sample E2E-TESTS start-for-impl-monit-test
   ```

2. **Verify aliveness monitoring**: The bundle is started, and its aliveness heartbeats are monitored implicitly by the Health Monitor agent. To verify this, check the Health Monitor agent's dumpsys:

   ```bash
   adb shell dumpsys com.google.sdv.ISdvAgent/hm
   ```

   Look for an entry similar to:

   ```
   ID: FQIN: instance1:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredSubscriberBundle/instance1
   is_healthy: Healthy
   last_hb_event: Ok(TrackingHeartbeat(ReceivedHeartbeat(SystemTime { tv_sec: 1774531783, tv_nsec: 820406969 })))
   monitor_alive: true
   ```

3. **Start the publishing service bundle instance**: The publishing bundle does not declare an orchestration configuration but can still be started using the `sdv_service_bundle` test helper tool.

   ```bash
   adb shell sdv_service_bundle start ignored:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredPublisherBundle/instance1
   ```

   Note that it does not matter if the subscriber was started before the publisher; the subscriber will correctly pick up the new publications using the topic availability API.

4. **Verify QoS monitoring**: To confirm that the three topics are being monitored, inspect the Health Monitor agent's internal state again:

   ```bash
   adb shell dumpsys com.google.sdv.ISdvAgent/hm
   ```

   Look for entries like:

   ```
   QOS MONITORING:
   MONITOR 0:
   ID:
   * HB topic: qos-hb-right-fog-light-status
   * HB unit_name: com-android-sdv-health-qos-heartbeat-qos-hb-right-fog-light-status
   * FQIN of receiver: instance1:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredSubscriberBundle/instance1
   MONITOR INTERNAL DATA:
   health status: Ok(Healthy)
   task running: true

   MONITOR 1:
   ID:
   * HB topic: qos-hb-gearbox-status
   * HB unit_name: com-android-sdv-health-qos-heartbeat-qos-hb-gearbox-status
   * FQIN of receiver: instance1:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredSubscriberBundle/instance1
   MONITOR INTERNAL DATA:
   health status: Ok(UnhealthyLatencyViolation)
   task running: true

   MONITOR 2:
   ID:
   * HB topic: qos-hb-left-fog-light-status
   * HB unit_name: com-android-sdv-health-qos-heartbeat-qos-hb-left-fog-light-status
   * FQIN of receiver: instance1:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredSubscriberBundle/instance1
   MONITOR INTERNAL DATA:
   health status: Ok(UnhealthyHBFrequencyViolation)
   task running: true
   ```

   This output shows one healthy topic, one with a frequency violation (the publisher is too slow), and one with a latency violation (artificially introduced by the subscriber).

   **Note:** You can also start the subscriber first to demonstrate that it waits for publication and does not report unhealthy QoS before the publisher starts:

   ```bash
   adb root
   adb shell sdv_service_bundle start ignored:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredSubscriberBundle/instance1
   ```

5. **Stop the publishing bundle** to verify that QoS publications are deregistered or report violations:

   ```bash
   adb shell sdv_service_bundle stop ignored:com.android.sdv.sample.oem.health.qos_monitoring.QosMonitoredPublisherBundle/instance1
   ```

## Appendix

The APEX skeleton configuration for this sample was generated with:

```bash
m vsidlc
cd ${ANDROID_BUILD_TOP}/system/software_defined_vehicle/samples/health/qos_monitoring
vsidlc --apex -c catalog -d ../../../health_monitor/catalog/ --purge --genrule -o .
```
