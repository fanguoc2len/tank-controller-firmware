#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "fw/controller.h"
#include "fw/hal.h"
#include "fw/sim.h"

static fw_controller_config_t default_controller_config(void)
{
    fw_controller_config_t config;

    config.start_fill_level_percent = 30.0f;
    config.stop_fill_level_percent = 92.0f;
    config.full_rearm_level_percent = 84.0f;
    config.low_switch_trip_level_percent = 24.0f;
    config.high_switch_trip_level_percent = 92.0f;
    config.dry_run_timeout_ticks = 8u;
    config.sensor_mismatch_timeout_ticks = 5u;
    return config;
}

static void require_true(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "TEST FAILED: %s\n", message);
        exit(1);
    }
}

static void run_tick(fw_controller_t *controller,
                     fw_sim_t *sim,
                     fw_hal_t *hal,
                     uint32_t tick,
                     fw_command_t command)
{
    fw_sensor_frame_t sensor = fw_sim_advance(sim, tick);
    fw_controller_step(controller, &sensor, &command);
    fw_hal_apply(hal, fw_controller_output(controller));
}

static void test_auto_fill_reaches_full(void)
{
    fw_controller_t controller;
    fw_controller_config_t config = default_controller_config();
    fw_sim_t sim;
    fw_sim_hal_ctx_t hal_ctx;
    fw_hal_t hal;
    fw_sim_config_t sim_config;
    uint32_t tick;

    sim_config.initial_level_percent = 18.0f;
    sim_config.fill_rate_percent_per_tick = 2.4f;
    sim_config.drain_rate_percent_per_tick = 0.18f;
    sim_config.source_drop_tick = 1000u;
    sim_config.source_restore_tick = 1001u;
    sim_config.source_available_at_boot = true;
    sim_config.force_high_switch_on = false;

    fw_controller_init(&controller, &config);
    fw_sim_init(&sim, &sim_config);
    hal_ctx.sim = &sim;
    hal = fw_sim_make_hal(&hal_ctx);

    for (tick = 0u; tick < 60u; ++tick) {
        fw_command_t command = {0};
        command.auto_enabled = true;
        run_tick(&controller, &sim, &hal, tick, command);
    }

    require_true(fw_controller_state(&controller) == FW_STATE_FULL, "controller should end in FULL");
    require_true(fw_controller_faults(&controller) == FW_FAULT_NONE, "normal fill should not fault");
    require_true(!fw_controller_output(&controller)->pump_on, "pump should be off when full");
    require_true(fw_controller_filtered_level(&controller) >= 90.0f, "level should be near full");
}

static void test_dry_run_fault_latches(void)
{
    fw_controller_t controller;
    fw_controller_config_t config = default_controller_config();
    fw_sim_t sim;
    fw_sim_hal_ctx_t hal_ctx;
    fw_hal_t hal;
    fw_sim_config_t sim_config;
    uint32_t tick;

    sim_config.initial_level_percent = 14.0f;
    sim_config.fill_rate_percent_per_tick = 2.0f;
    sim_config.drain_rate_percent_per_tick = 0.10f;
    sim_config.source_drop_tick = 0u;
    sim_config.source_restore_tick = 1000u;
    sim_config.source_available_at_boot = true;
    sim_config.force_high_switch_on = false;

    fw_controller_init(&controller, &config);
    fw_sim_init(&sim, &sim_config);
    hal_ctx.sim = &sim;
    hal = fw_sim_make_hal(&hal_ctx);

    for (tick = 0u; tick < 20u; ++tick) {
        fw_command_t command = {0};
        command.auto_enabled = true;
        run_tick(&controller, &sim, &hal, tick, command);
    }

    require_true((fw_controller_faults(&controller) & FW_FAULT_DRY_RUN) != 0u,
                 "dry-run fault should latch");
    require_true(fw_controller_state(&controller) == FW_STATE_FAULT, "controller should enter FAULT");
    require_true(fw_controller_output(&controller)->alarm_on, "alarm should turn on in fault");
}

static void test_manual_override_starts_and_stops(void)
{
    fw_controller_t controller;
    fw_controller_config_t config = default_controller_config();
    fw_sim_t sim;
    fw_sim_hal_ctx_t hal_ctx;
    fw_hal_t hal;
    fw_sim_config_t sim_config;

    sim_config.initial_level_percent = 58.0f;
    sim_config.fill_rate_percent_per_tick = 1.6f;
    sim_config.drain_rate_percent_per_tick = 0.12f;
    sim_config.source_drop_tick = 1000u;
    sim_config.source_restore_tick = 1001u;
    sim_config.source_available_at_boot = true;
    sim_config.force_high_switch_on = false;

    fw_controller_init(&controller, &config);
    fw_sim_init(&sim, &sim_config);
    hal_ctx.sim = &sim;
    hal = fw_sim_make_hal(&hal_ctx);

    run_tick(&controller, &sim, &hal, 0u, (fw_command_t) {
        .manual_start = true,
    });
    require_true(fw_controller_state(&controller) == FW_STATE_MANUAL, "manual start should enter MANUAL");
    require_true(fw_controller_output(&controller)->pump_on, "manual start should enable pump");

    run_tick(&controller, &sim, &hal, 1u, (fw_command_t) {
        .manual_stop = true,
    });
    require_true(fw_controller_state(&controller) == FW_STATE_IDLE, "manual stop should return to IDLE");
    require_true(!fw_controller_output(&controller)->pump_on, "manual stop should disable pump");
}

static void test_sensor_fault_detected(void)
{
    fw_controller_t controller;
    fw_controller_config_t config = default_controller_config();
    fw_sim_t sim;
    fw_sim_hal_ctx_t hal_ctx;
    fw_hal_t hal;
    fw_sim_config_t sim_config;
    uint32_t tick;

    sim_config.initial_level_percent = 40.0f;
    sim_config.fill_rate_percent_per_tick = 1.0f;
    sim_config.drain_rate_percent_per_tick = 0.05f;
    sim_config.source_drop_tick = 1000u;
    sim_config.source_restore_tick = 1001u;
    sim_config.source_available_at_boot = true;
    sim_config.force_high_switch_on = true;

    fw_controller_init(&controller, &config);
    fw_sim_init(&sim, &sim_config);
    hal_ctx.sim = &sim;
    hal = fw_sim_make_hal(&hal_ctx);

    for (tick = 0u; tick < 12u; ++tick) {
        run_tick(&controller, &sim, &hal, tick, (fw_command_t) {
            .auto_enabled = true,
        });
    }

    require_true((fw_controller_faults(&controller) & FW_FAULT_SENSOR_MISMATCH) != 0u,
                 "sensor mismatch should raise a fault");
    require_true(fw_controller_state(&controller) == FW_STATE_FAULT,
                 "sensor mismatch should move the controller into FAULT");
    require_true(fw_event_log_count(fw_controller_log(&controller)) == 4u,
                 "sensor fault scenario should log only boot, idle, full, and fault");
}

int main(void)
{
    test_auto_fill_reaches_full();
    test_dry_run_fault_latches();
    test_manual_override_starts_and_stops();
    test_sensor_fault_detected();
    printf("All tank-controller tests passed.\n");
    return 0;
}
