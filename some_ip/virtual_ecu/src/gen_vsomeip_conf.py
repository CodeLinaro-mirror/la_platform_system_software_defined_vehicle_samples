#!/usr/bin/env python3
# Copyright (C) 2026 The Android Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

import enum
import argparse
import functools
import json
import sys

def to_hex_str(number):
  return f"0x{number:04x}"

def to_event_id(service, offset):
  return to_hex_str(int(service.value / 0x10 + 0x8000 + offset))

def to_eventgroup_id(service, offset):
  return to_hex_str(int(service.value / 0x10 + 0x9000 + offset))

def to_port(service, instance_idx, reliable):
  return str(service)[2:4] + str(instance_idx) + ("0" if reliable else "1")

class Mode(enum.Enum):
  DEVICE = "device"
  HOST = "host"

class Application(enum.Enum):
  VEHICLE_DATA_SAMPLE = "vehicle_data_sample"
  TIRE_PRESSURE_SAMPLE = "tire_pressure_sample"
  HELLO_SAMPLE = "hello_service_sample"
  SDV_HELLO_SAMPLE = "sdv_hello_sample"
  VEHICLE_HEALTH_MONITOR_SAMPLE = "vehicle_health_monitor_sample"
  COUNTER_TESTER = "counter_tester"
  GROUP_TESTER = "group_tester"
  HEY_TESTER = "hey_tester"
  SDV_HELLO_TESTER = "sdv_hello_tester"
  SIDE_MIRROR_TESTER = "side_mirror_tester"
  TEMPERATURE_TESTER = "temperature_tester"
  ROAD_SENSOR = "road_sensor"
  OBJECT_SENSOR_TESTER = "object_sensor"
  CUJ_CORE_026_SOMEIP = "cuj_core_026_someip"
  CUJ_CORE_023_SOMEIP = "cuj_core_023_someip"
  PUBSUB_BENCHMARK = "pubsub_benchmark"
  ROBUSTNESS_TESTER = "robustness_tester"

  def __str__(self):
    return self.value

class Service(enum.Enum):
  VEHICLE_DATA = 0x2100
  TIRE_PRESSURE = 0x4100
  HELLO_SAMPLE = 0x4200
  SDV_HELLO_SAMPLE = 0x4300
  VEHICLE_HEALTH_MONITOR_SAMPLE = 0x4400
  ROAD_SENSOR_TESTER = 0x3100
  GROUP = 0x3200
  TEMPERATURE_TESTER = 0x3300
  OBJECT_SENSOR = 0x3400
  COUNTER = 0x3700
  HEY_TESTER = 0x3800
  SDV_HELLO_TESTER = 0x3900
  SIDE_MIRROR_TESTER = 0x4000
  CUJ_CORE_026_SOMEIP = 0x5100
  CUJ_CORE_023_SOMEIP = 0x5200
  PUBSUB_BENCHMARK = 0x6100
  ROBUSTNESS_TESTER = 0x7100

  def __str__(self):
    return to_hex_str(self.value)

class ConfigEncoder(json.JSONEncoder):
  def default(self, obj):
    if isinstance(obj, enum.Enum):
      return str(obj)

    return json.JSONEncoder.default(self, obj)

BASE_CONF = {
  "service-discovery": {
    "port": "30490",
    "protocol": "udp",
  },
  "local_ip": {
    Mode.DEVICE: "192.168.98.3",
    Mode.HOST: "192.168.98.1"
  },
  # The service ID is re-used as application id as we have a 1:1 mapping for
  # application and service.
  "applications": {
    Application.VEHICLE_DATA_SAMPLE: str(Service.VEHICLE_DATA),
    Application.SDV_HELLO_TESTER: str(Service.SDV_HELLO_TESTER),
    Application.TIRE_PRESSURE_SAMPLE: str(Service.TIRE_PRESSURE),
    Application.HELLO_SAMPLE: str(Service.HELLO_SAMPLE),
    Application.ROAD_SENSOR: str(Service.ROAD_SENSOR_TESTER),
    Application.SDV_HELLO_SAMPLE: str(Service.SDV_HELLO_SAMPLE),
    Application.VEHICLE_HEALTH_MONITOR_SAMPLE: str(Service.VEHICLE_HEALTH_MONITOR_SAMPLE),
    Application.COUNTER_TESTER: str(Service.COUNTER),
    Application.OBJECT_SENSOR_TESTER: str(Service.OBJECT_SENSOR),
    Application.GROUP_TESTER: str(Service.GROUP),
    Application.HEY_TESTER: str(Service.HEY_TESTER),
    Application.SIDE_MIRROR_TESTER: str(Service.SIDE_MIRROR_TESTER),
    Application.CUJ_CORE_026_SOMEIP: str(Service.CUJ_CORE_026_SOMEIP),
    Application.CUJ_CORE_023_SOMEIP: str(Service.CUJ_CORE_023_SOMEIP),
    Application.PUBSUB_BENCHMARK: str(Service.PUBSUB_BENCHMARK),
    Application.TEMPERATURE_TESTER: str(Service.TEMPERATURE_TESTER),
    Application.ROBUSTNESS_TESTER: str(Service.ROBUSTNESS_TESTER)
  },
  # Services and their respective events/eventgroups
  "services": {
    Application.VEHICLE_DATA_SAMPLE: {
      Service.VEHICLE_DATA: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        },
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [1]
        }
      ]
    },
    Application.TIRE_PRESSURE_SAMPLE: {
      Service.TIRE_PRESSURE: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "3000",
          "eventgroups": [0]
        },
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "3000",
          "eventgroups": [1]
        }
      ]
    },
    Application.HELLO_SAMPLE: {
      Service.HELLO_SAMPLE: {}
    },
    Application.SDV_HELLO_SAMPLE: {},
    Application.SDV_HELLO_TESTER: {
      Service.SDV_HELLO_TESTER: {}
    },
    Application.VEHICLE_HEALTH_MONITOR_SAMPLE: {
      Service.VEHICLE_HEALTH_MONITOR_SAMPLE: {}
    },
    Application.HEY_TESTER: {
      Service.HEY_TESTER: {}
    },
    Application.TEMPERATURE_TESTER: {
      Service.TEMPERATURE_TESTER: {}
    },
    Application.GROUP_TESTER: {
      Service.GROUP: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        },
      ]
    },
    Application.COUNTER_TESTER: {
      Service.COUNTER: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        },
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0, 1]
        }
      ]
    },
    Application.SIDE_MIRROR_TESTER: {
      Service.SIDE_MIRROR_TESTER: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        }
      ]
    },
    Application.ROAD_SENSOR: {
      Service.ROAD_SENSOR_TESTER: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        }
      ]
    },
    Application.OBJECT_SENSOR_TESTER: {
      Service.OBJECT_SENSOR: [
                {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        }
      ]
    },
    Application.CUJ_CORE_026_SOMEIP: {
      Service.CUJ_CORE_026_SOMEIP: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0, 1]
        },
      ]
    },
    Application.CUJ_CORE_023_SOMEIP: {
      Service.CUJ_CORE_023_SOMEIP: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        },
      ]
    },
    Application.PUBSUB_BENCHMARK: {
      Service.PUBSUB_BENCHMARK: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        },
      ]
    },
    Application.ROBUSTNESS_TESTER: {
      Service.ROBUSTNESS_TESTER: [
        {
          "is_field": False,
          "is_reliable": True,
          "update-cycle": "1000",
          "eventgroups": [0]
        }
      ]
    }
  },
  "instances": {
    Service.VEHICLE_DATA: ["0x1000"],
    Service.TIRE_PRESSURE: ["0x1000"],
    Service.HELLO_SAMPLE: ["0x1000"],
    Service.SDV_HELLO_SAMPLE: ["0x1000"],
    Service.VEHICLE_HEALTH_MONITOR_SAMPLE: ["0x1000"],
    Service.COUNTER: ["0x1000"],
    Service.OBJECT_SENSOR: ["0x1000"],
    Service.GROUP: ["0x1000"],
    Service.ROAD_SENSOR_TESTER: ["0x1000"],
    Service.HEY_TESTER: ["0x1000"],
    Service.SDV_HELLO_TESTER: ["0x1000"],
    Service.SIDE_MIRROR_TESTER: ["0x1000", "0x2000"],
    Service.TEMPERATURE_TESTER: ["0x1000"],
    Service.CUJ_CORE_026_SOMEIP: ["0x1000"],
    Service.CUJ_CORE_023_SOMEIP: ["0x1000"],
    Service.PUBSUB_BENCHMARK: ["0x1000"],
    Service.ROBUSTNESS_TESTER: ["0x1000"]
  },
  "log_file": {
    Mode.DEVICE: "/data/vsomeip.log",
    Mode.HOST: "/tmp/vsomeip.log",
  }
}

def get_unicast(mode, app):
  return BASE_CONF["local_ip"][mode]

def get_logging(mode, app):
  return {
      "level": "trace",
      "console": True,
      "file": {
        "enable": True,
        "path": BASE_CONF["log_file"][mode]
      },
      "dlt": False,
      "version": {
        "enable": False
      }
  }

def get_tracing(mode, app):
  return {
    "enable": True,
    "sd_enable": True
  }

def get_service_discovery(mode, app):
  return {
    **BASE_CONF["service-discovery"],
    "enable": True,
    "multicast": "224.0.0.0",
    "initial_delay_min": "10",
    "initial_delay_max": "100",
    "repetitions_base_delay": "200",
    "repetitions_max": "3",
    "ttl": "3",
    "cyclic_offer_delay": "2000",
    "request_response_delay": "1500"
  }

def get_applications(mode, app):
  return [
    {"name": app, "id": BASE_CONF["applications"][app]}
  ]

def get_services(mode, app):
  return [
    {
      "service": service,
      "instance": instance,
      "reliable": {
        "port": to_port(service, instance_idx, True),
        "magic-cookies": False
      },
      "unreliable": to_port(service, instance_idx, False),
      "events": get_events(service, spec),
      "eventgroups": get_eventgroups(service, spec)
    }
    for service, spec in BASE_CONF["services"][app].items() for instance_idx, instance in enumerate(BASE_CONF["instances"][service])
  ]

def get_events(service, spec):
  return [
    {
      "event": to_event_id(service, count),
      "is_field": spec["is_field"],
      "is_reliable": spec["is_reliable"],
      "update-cycle": spec["update-cycle"]
    }
    for count, spec in enumerate(spec)
  ]

def get_eventgroups(service, spec_):
  if not spec_:
    return []

  groups = {}

  for event, spec in enumerate(spec_):
    event_id = to_event_id(service, event)

    for eventgroup in spec["eventgroups"]:
      eventgroup_id = to_eventgroup_id(service, eventgroup)

      try:
        groups[eventgroup_id].append(event_id)
      except KeyError:
        groups[eventgroup_id] = [event_id]

  return [
    {
      "eventgroup": key,
      "events": value
    }
    for key, value in groups.items()
  ]

def get_arg_parser():
  parser = argparse.ArgumentParser(description="vsomeip config. generator")

  parser.add_argument(
    "--mode",
    required=True,
    choices=[mode.value for mode in Mode],
    help="Where the vsomeip daemon will run",
  )

  parser.add_argument(
    "--application",
    required=True,
    choices=[app.value for app in Application],
    help="The application to generate the vsomeip conf. for",
  )

  return parser

def main():
  parser = get_arg_parser()
  args = parser.parse_args()
  mode = Mode(args.mode)
  app = Application(args.application)

  config = dict()
  config["unicast"] = get_unicast(mode=mode, app=app)
  if mode == Mode.HOST:
    config["routing"] = str(app)
  else:
    config["routing"] = "SampleStack"
  config["applications"] = get_applications(mode=mode, app=app)
  config["services"] = get_services(mode=mode, app=app)
  config["logging"] = get_logging(mode=mode, app=app)
  config["service-discovery"] = get_service_discovery(mode=mode, app=app)
  config["tracing"] = get_tracing(mode=mode, app=app)

  json.dump(config, sys.stdout, indent=2, cls=ConfigEncoder)

if __name__ == "__main__":
  main()
