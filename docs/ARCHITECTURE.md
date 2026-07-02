# Architecture

## Control Model

The firmware treats the tank controller as a periodic task:

1. Sample sensors.
2. Filter noisy level input.
3. Check safety conditions.
4. Update the state machine.
5. Emit outputs through the HAL.

That shape maps well onto bare-metal superloops, timer-driven tasks, or RTOS
threads.

## States

- `BOOT`: initial one-shot startup state.
- `IDLE`: controller is healthy and waiting.
- `FILLING`: pump and inlet valve are active.
- `FULL`: filling is complete and hysteresis holds the system stable.
- `MANUAL`: operator has forced the pump on.
- `FAULT`: outputs are disabled until an acknowledge command clears the fault.

## Safety Logic

- `FW_FAULT_DRY_RUN`: pump requested flow but the source line is unavailable for
  too long.
- `FW_FAULT_SENSOR_MISMATCH`: analog level and discrete float switches disagree
  for multiple consecutive samples.

Both faults are latched. This is deliberate: a real pump controller should not
silently resume operation after uncertain conditions.

## Why This Looks Embedded

- No dynamic allocation
- No OS dependency
- Fixed-size buffers
- Inputs and outputs modeled explicitly
- Pure logic separated from hardware callbacks
- Repeatable host tests
