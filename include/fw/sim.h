#ifndef FW_SIM_H
#define FW_SIM_H

#include <stdbool.h>
#include <stdint.h>

#include "fw/common.h"
#include "fw/hal.h"

typedef struct {
    float initial_level_percent;
    float fill_rate_percent_per_tick;
    float drain_rate_percent_per_tick;
    uint32_t source_drop_tick;
    uint32_t source_restore_tick;
    bool source_available_at_boot;
    bool force_high_switch_on;
} fw_sim_config_t;

typedef struct {
    float actual_level_percent;
    float fill_rate_percent_per_tick;
    float drain_rate_percent_per_tick;
    uint32_t source_drop_tick;
    uint32_t source_restore_tick;
    bool source_available;
    bool force_high_switch_on;
    fw_output_t latched_output;
} fw_sim_t;

typedef struct {
    fw_sim_t *sim;
} fw_sim_hal_ctx_t;

void fw_sim_init(fw_sim_t *sim, const fw_sim_config_t *config);
fw_sensor_frame_t fw_sim_advance(fw_sim_t *sim, uint32_t tick);
fw_hal_t fw_sim_make_hal(fw_sim_hal_ctx_t *ctx);

#endif
