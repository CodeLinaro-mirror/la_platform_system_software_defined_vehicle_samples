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

# Introduction

This is a series of demo applications related to SOME/IP. They use the vsomeip
implementation as SOME/IP stack.

## Running the code

The binaries declared in the `Android.bp` file will be built for both the target
and the host. Use the instructions below to run on the specific context.

One side has to run the `virtual_ecu`` application, which offers SOME/IP services
and the other one has to run a tester application, which consumes some of the
SOME/IP services.

There are specific vsomeip configuration files for each side (host/target) and
for each application. Those are deployed in `/vendor/etc/vsomeip` for the target
and in `$ANDROID_HOST_OUT/etc/vsomeip` for the host.

Here is an example for running the `virtual_ecu` on the host and the
`counter_tester` on the target:

* Host (within the AOSP build environment):

```sh
VSOMEIP_CONFIGURATION=$ANDROID_HOST_OUT/etc/vsomeip/virtual_ecu.json \
    "$ANDROID_HOST_OUT/bin/sdv_vsomeip_virtual_ecu"
```

* Target:

```sh
APP=counter_tester
APP_ARGS="-i 10 -c 10"
VSOMEIP_CONFIGURATION=/vendor/etc/vsomeip/$APP.json \
    "/vendor/bin/sdv_vsomeip_$APP" $APP_ARGS
```

# SOME/IP Applications available

The sections below will describe the SOME/IP applications available as well as
their parameters/configurations.

## virtual_ecu application (0x1000)

  A simple ECU for testing purposes.

### Services

Services are announced (i.e service discovery) every 2 seconds using multicast
to port 30490/udp.

#### HelloService

A service that greets whoever calls it. It can also scream the caller's name if
it desires so.

|   ID   |  Instance  | Type     | Port |
|:------:|:----------:|:--------:|:----:|
| 0x3500 | 0x1000     | Reliable | 3500 |

##### Methods

* `string sayHello(string: name)`

  Given a `name`, returns "Hey {name}".

  |   ID   | Type           |
  |:------:|:--------------:|
  | 0x1000 | REQUEST (0x00) |

* `string sayHelloLoudly(string: name)`

  Given a `name`, returns "Hey {NAME}".

  |   ID   | Type           |
  |:------:|:--------------:|
  | 0x1001 | REQUEST (0x00) |

##### Events

No events

#### DateTimeService

A service to notify subscribers of the current date/time using a Unix timestamp
(a.k.a. Unix epoch).

|   ID   |  Instance  |     Type     | Port |
|:------:|:----------:|:------------:|:----:|
| 0x3600 | 0x1000     | Non-reliable | 3600 |

##### Methods

No methods

##### Events

* `void now(uint64)`

  Sent every second or when the counter ends. It contains the current state of
  the counter.

  |   ID   | Type                | Period  | Group  |
  |:------:|:-------------------:|:-------:|:------:|
  | 0x8360 | NOTIFICATION (0x02) | 1 sec.  | 0x9360 |

#### CounterService

A service that counts down from a given input number at a given interval. When
counting down, the state of the counter is reported via event.

|   ID   |  Instance  |  Type    | Port |
|:------:|:----------:|:--------:|:----:|
| 0x3700 | 0x1000     | Reliable | 3700 |

##### Methods

* `void triggerCounter(CounterData: counter)`

  Arms the counter count down from the given start number at the given interval.
  The `CounterData` struct is defined as:
  ```
  struct CounterData {
    uint8 interval; // ms
    uint32 counter;
  }
  ```

  The state of the counter is reported periodically via an event (see below).

  |   ID   | Type                     |
  |:------:|:------------------------:|
  | 0x1000 | REQUEST_NO_RETURN (0x01) |

* `void stopCounter()`

  Force the count down to stop (it also stops reporting).

  |   ID   | Type                     |
  |:------:|:------------------------:|
  | 0x1001 | REQUEST_NO_RETURN (0x01) |

##### Events

* `void tick(CounterData: counter)`

  Sent at every tick of the counter. It contains the current state of
  the counter.

  |   ID   | Type                | Period  | Group  |
  |:------:|:-------------------:|:-------:|:------:|
  | 0x8370 | NOTIFICATION (0x02) | 1 sec.  | 0x9370 |

* `void overflow()`

  Sent when the counter overflows (i.e reaches zero)

  |   ID   | Type                | Period  |     Group      |
  |:------:|:-------------------:|:-------:|:--------------:|
  | 0x8371 | NOTIFICATION (0x02) | 1 sec.  | 0x9370, 0x9371 |

----

## tester applications
