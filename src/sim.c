#include "fw/sim.h"

static float fw_clamp_level(float value)
{
    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > 100.0f) {
        return 100.0f;
    }
    return value;
}

static void fw_sim_set_pump(bool value, void *ctx)
{
    fw_sim_hal_ctx_t *hal_ctx = (fw_sim_hal_ctx_t *) ctx;
    hal_ctx->sim->latched_output.pump_on = value;
}

static void fw_sim_set_valve(bool value, void *ctx)
{
    fw_sim_hal_ctx_t *hal_ctx = (fw_sim_hal_ctx_t *) ctx;
    hal_ctx->sim->latched_output.inlet_valve_on = value;
}

static void fw_sim_set_alarm(bool value, void *ctx)
{
    fw_sim_hal_ctx_t *hal_ctx = (fw_sim_hal_ctx_t *) ctx;
    hal_ctx->sim->latched_output.alarm_on = value;
}

void fw_sim_init(fw_sim_t *sim, const fw_sim_config_t *config)
{
    sim->actual_level_percent = config->initial_level_percent;
    sim->fill_rate_percent_per_tick = config->fill_rate_percent_per_tick;
    sim->drain_rate_percent_per_tick = config->drain_rate_percent_per_tick;
    sim->source_drop_tick = config->source_drop_tick;
    sim->source_restore_tick = config->source_restore_tick;
    sim->source_available = config->source_available_at_boot;
    sim->force_high_switch_on = config->force_high_switch_on;
    sim->latched_output.pump_on = false;
    sim->latched_output.inlet_valve_on = false;
    sim->latched_output.alarm_on = false;
}

fw_sensor_frame_t fw_sim_advance(fw_sim_t *sim, uint32_t tick)
{
    fw_sensor_frame_t frame;
    float noise;

    if (tick == sim->source_drop_tick) {
        sim->source_available = false;
    }
    if (tick == sim->source_restore_tick) {
        sim->source_available = true;
    }

    if (sim->latched_output.pump_on && sim->latched_output.inlet_valve_on && sim->source_available) {
        sim->actual_level_percent += sim->fill_rate_percent_per_tick;
    } else {
        sim->actual_level_percent -= sim->drain_rate_percent_per_tick;
    }
    sim->actual_level_percent = fw_clamp_level(sim->actual_level_percent);

    noise = (float) ((int) (tick % 5u) - 2) * 0.15f;

    frame.tick = tick;
    frame.raw_level_percent = fw_clamp_level(sim->actual_level_percent + noise);
    frame.low_level_switch = sim->actual_level_percent <= 22.0f;
    frame.high_level_switch = sim->force_high_switch_on || sim->actual_level_percent >= 95.0f;
    frame.source_available = sim->source_available;
    return frame;
}

fw_hal_t fw_sim_make_hal(fw_sim_hal_ctx_t *ctx)
{
    fw_hal_t hal;

    hal.set_pump = fw_sim_set_pump;
    hal.set_valve = fw_sim_set_valve;
    hal.set_alarm = fw_sim_set_alarm;
    hal.ctx = ctx;
    return hal;
}
