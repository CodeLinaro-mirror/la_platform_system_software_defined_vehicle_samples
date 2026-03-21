# Telemetry Simulator Samples

## Simulator

Telemetry provides a [tooling](../../../telemetry/simulator) for a simpler way of simulating data
processing performed by Telemetry service. The simulator allows users to:

* specify which metrics configurations to run,
* define how they should be added, activated, deactivated or removed,
* simulate simple data sources which publish user-specified messages.

## Bash script for running the simulator

The [run_simulator.sh](run_simulator.sh) is an interactive script to run the simulator.
You can use it to simulate your own configurations and data. By default, as a sample, it uses both
metrics and publisher configurations from the [average_speed](average_speed/) directory.
