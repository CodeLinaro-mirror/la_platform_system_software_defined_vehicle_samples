<!--
  Copyright (C) 2024 The Android Open Source Project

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

# Deadline scheduling service bundle sample in Rust

The sample shows how the service bundle can read scheduling configuration and
apply it to the created application thread.

Sample consists of two sub samples, one for setting deadline scheduling policy
and the other that sets CPU affinity and FIFO scheduling policy.

## Deadline scheduling sample

This sample shows deadline scheduling policy.

Warning: deadline scheduling policy can't be used together with setting CPU
affinity (see
https://docs.kernel.org/scheduler/sched-deadline.html#tasks-cpu-affinity). For
an example on how to use CPU affinity, see details further.

```bash
# Restart adbd with root permissions.
# This is required to make a Binder call to the Lifecycle Manager.
adb root

# Starts LifecycleRustDeadlineSchedServiceBundle service bundle (emulates the orchestrator calling `startService` method on the Lifecycle Manager API).
adb shell sdv_service_bundle start local-vm:com.sdv.google.sample.lifecycle.apex.LifecycleRustDeadlineSchedServiceBundle/instance-1

# Gather sample logs.
adb shell logcat *:F oem_deadline_sched_se..:*

# If the command executed successfully, you should see the following messages in the log output:
# Setting thread scheduling parameters result: 0, errno: Success (os error 0)

# In addition to verify that the changes took place
# Obtain the sample process id from the logcat logs.
# You should see the logs in the following format:
# 11-14 08:54:53.628   535   540 D oem_deadline_sched_se..: Setting thread scheduling parameters result: 0, errno: Success (os error 0)
# Make a note of process id which is 535 in this case but it could be a different number in your logs.

# Check for deadline scheduling policy changes:
adb shell 'for pid in $(ps -o tid --pid <YOUR_PID> | tail -n +3); do chrt -p $pid; done'

# You should see among the list of values in the output
#pid <THREAD_PID>'s current scheduling policy: SCHED_DEADLINE

# THREAD_PID could be any value here
```

## Affinity scheduling sample

This sample shows CPU affinity changes.

```bash
# Restart adbd with root permissions.
# This is required to make a Binder call to the Lifecycle Manager.
adb root

# Starts LifecycleRustDeadlineSchedServiceBundle service bundle (emulates the orchestrator calling `startService` method on the Lifecycle Manager API).
adb shell sdv_service_bundle start local-vm:com.sdv.google.sample.lifecycle.apex.LifecycleRustAffinitySchedServiceBundle/instance-1

# Gather sample logs.
adb shell logcat *:F oem_deadline_sched_se..:*

# If the command executed successfully, you should see the following messages in the log output:
# Setting CPU affinity result: Ok(())

# In addition to verify that the changes took place
# Obtain the sample process id from the logcat logs.
# You should see the logs in the following format:
# 11-14 08:54:53.628   535   540 D oem_deadline_sched_se..: Setting CPU affinity result: Ok(())
# Make a note of process id which is 535 in this case but it could be a different number in your logs.

# Obtain a thread id (TID) using the process id we got in the previous step
adb shell ps -T -p <PROCESS_PID> | grep "sched_thread"

# Output should look similar to the following
# 107009         535   710   387   10962772  12676 hrtimer_nanosleep   0 S sched_thread
# Third column (710) is the thread id which we would use in the next command.

# Check for affinity values using the <THREAD_ID> obtained in the previous step.
adb shell taskset -p <THREAD_PID>

# You should the following output:
# pid <THREAD_ID>'s current affinity mask: 3
```
