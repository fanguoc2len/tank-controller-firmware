# Tank Controller Firmware

Embedded-style firmware project for an automatic water tank controller. The code
is written in portable C, split into firmware modules, and runnable on a host
PC without a development board.

This is a strong internship portfolio project because it shows the parts teams
actually care about in embedded work:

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

## Build And Run

```bash
cd tank-controller-firmware
make
make test
make run
```

If you turn this folder into its own GitHub repository, the included
`.github/workflows/ci.yml` will run the build and tests automatically.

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

## Interview Talking Points

- Explain why the firmware uses hysteresis: it prevents relay chatter around
  the fill threshold.
- Explain why dry-run is latched: pumps should not oscillate on bad input.
- Show how the same controller can run on STM32, ESP32, or AVR by swapping only
  the HAL callbacks.
- Point out that host simulation lets you validate firmware logic before lab
  hardware is ready.

## Porting To Real Hardware

1. Replace the simulator callbacks with GPIO, ADC, and timer drivers.
2. Feed `fw_controller_step()` from a 10 ms or 100 ms periodic task.
3. Map analog tank level, low-level switch, and high-level switch into
   `fw_sensor_frame_t`.
4. Drive pump relay, valve, and buzzer from `fw_output_t`.

More detail is in [docs/ARCHITECTURE.md](/mnt/d/cpp/tank-controller-firmware/docs/ARCHITECTURE.md).

## License

MIT, see [LICENSE](/mnt/d/cpp/tank-controller-firmware/LICENSE).
