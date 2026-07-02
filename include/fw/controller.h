#ifndef FW_CONTROLLER_H
#define FW_CONTROLLER_H

#include "fw/common.h"
#include "fw/event_log.h"
#include "fw/filter.h"

typedef struct {
    float start_fill_level_percent;
    float stop_fill_level_percent;
    float full_rearm_level_percent;
    float low_switch_trip_level_percent;
    float high_switch_trip_level_percent;
    uint32_t dry_run_timeout_ticks;
    uint32_t sensor_mismatch_timeout_ticks;
} fw_controller_config_t;

typedef struct {
    fw_controller_config_t config;
    fw_moving_average_t level_filter;
    fw_event_log_t event_log;
    fw_output_t output;
    fw_state_t state;
    uint32_t faults;
    uint32_t dry_run_ticks;
    uint32_t mismatch_ticks;
    float filtered_level_percent;
    bool manual_mode;
    bool boot_announced;
} fw_controller_t;

void fw_controller_init(fw_controller_t *controller, const fw_controller_config_t *config);
void fw_controller_step(fw_controller_t *controller,
                        const fw_sensor_frame_t *sensor,
                        const fw_command_t *command);

fw_state_t fw_controller_state(const fw_controller_t *controller);
uint32_t fw_controller_faults(const fw_controller_t *controller);
float fw_controller_filtered_level(const fw_controller_t *controller);
const fw_output_t *fw_controller_output(const fw_controller_t *controller);
const fw_event_log_t *fw_controller_log(const fw_controller_t *controller);

#endif
