#ifndef FW_COMMON_H
#define FW_COMMON_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    FW_STATE_BOOT = 0,
    FW_STATE_IDLE,
    FW_STATE_FILLING,
    FW_STATE_FULL,
    FW_STATE_MANUAL,
    FW_STATE_FAULT
} fw_state_t;

typedef enum {
    FW_FAULT_NONE = 0,
    FW_FAULT_DRY_RUN = 1u << 0,
    FW_FAULT_SENSOR_MISMATCH = 1u << 1
} fw_fault_mask_t;

typedef struct {
    uint32_t tick;
    float raw_level_percent;
    bool low_level_switch;
    bool high_level_switch;
    bool source_available;
} fw_sensor_frame_t;

typedef struct {
    bool auto_enabled;
    bool manual_start;
    bool manual_stop;
    bool acknowledge_fault;
} fw_command_t;

typedef struct {
    bool pump_on;
    bool inlet_valve_on;
    bool alarm_on;
} fw_output_t;

#endif
