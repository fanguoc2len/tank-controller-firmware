# Tank Controller Firmware

[![CI](https://github.com/fanguoc2len/tank-controller-firmware/actions/workflows/ci.yml/badge.svg)](https://github.com/fanguoc2len/tank-controller-firmware/actions/workflows/ci.yml)

Embedded-style firmware project for an automatic water tank controller. The code
is written in portable C, split into firmware modules, and runnable on a host
PC without a development board.

The project demonstrates core practices used in embedded firmware:

- deterministic control logic with a clear finite-state machine
- driver abstraction through a tiny HAL layer
- sensor filtering and switch cross-checking
- latched fault handling with operator acknowledge
- host-side simulation and repeatable tests
- CI-ready repository structure for GitHub
- clean build artifacts and documentation

## Features

- Auto fill based on low/high level thresholds
- Manual override mode for operator control
- Dry-run protection when the source line is empty
- Sensor mismatch detection between analog level and float switches
- Ring-buffer event log for debugging and traceability
- Plant simulator that behaves like a real tank and inlet source

## System Architecture

```mermaid
flowchart LR
    Sensors["Level sensor<br/>float switches<br/>source availability"] --> Filter["Moving-average filter"]
    Commands["Auto / manual / acknowledge commands"] --> Controller["Controller state machine"]
    Filter --> Safety["Safety validation"]
    Safety --> Controller
    Controller --> Outputs["Output model"]
    Outputs --> HAL["HAL callbacks"]
    HAL --> Actuators["Pump<br/>inlet valve<br/>buzzer"]
    Controller --> Log["Ring-buffer event log"]
    Plant["Host plant simulator"] --> Sensors
    Actuators -. simulated feedback .-> Plant
    Tests["Unit tests"] -.-> Controller
    Tests -.-> Safety
```

The controller and safety logic are platform-independent. The HAL connects
them either to the included plant simulator or to real target drivers.

## Build And Run

```bash
cd tank-controller-firmware
make
make test
make run
```

The included `.github/workflows/ci.yml` runs the build and tests automatically
for pushes and pull requests.

## Project Layout

```text
include/fw/
  common.h       shared data structures and enums
  controller.h   firmware state machine
  hal.h          output abstraction for target drivers
  sim.h          host-side tank plant simulator
  filter.h       moving-average filter
  event_log.h    ring-buffer event trace

src/
  controller.c   core control and fault logic
  sim.c          water-tank simulator
  hal.c          HAL adapter
  main.c         demo scenarios

tests/
  test_controller.c
```

## Design Rationale

- Hysteresis prevents relay chatter around the fill threshold.
- Latched dry-run faults prevent the pump from oscillating on invalid input.
- HAL callbacks allow the same controller logic to target STM32, ESP32, or AVR.
- Host simulation validates firmware logic before lab hardware is available.

## Porting To Real Hardware

1. Replace the simulator callbacks with GPIO, ADC, and timer drivers.
2. Feed `fw_controller_step()` from a 10 ms or 100 ms periodic task.
3. Map analog tank level, low-level switch, and high-level switch into
   `fw_sensor_frame_t`.
4. Drive pump relay, valve, and buzzer from `fw_output_t`.

More detail is available in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## License

MIT, see [LICENSE](LICENSE).
