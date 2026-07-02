#include <stdio.h>
#include <string.h>

#include "fw/controller.h"
#include "fw/event_log.h"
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

static fw_sim_config_t scenario_normal_fill(void)
{
    fw_sim_config_t config;

    config.initial_level_percent = 18.0f;
    config.fill_rate_percent_per_tick = 2.4f;
    config.drain_rate_percent_per_tick = 0.18f;
    config.source_drop_tick = 1000u;
    config.source_restore_tick = 1001u;
    config.source_available_at_boot = true;
    config.force_high_switch_on = false;
    return config;
}

static fw_sim_config_t scenario_fault_recovery(void)
{
    fw_sim_config_t config;

    config.initial_level_percent = 16.0f;
    config.fill_rate_percent_per_tick = 2.1f;
    config.drain_rate_percent_per_tick = 0.20f;
    config.source_drop_tick = 18u;
    config.source_restore_tick = 38u;
    config.source_available_at_boot = true;
    config.force_high_switch_on = false;
    return config;
}

static fw_sim_config_t scenario_sensor_fault(void)
{
    fw_sim_config_t config;

    config.initial_level_percent = 42.0f;
    config.fill_rate_percent_per_tick = 1.8f;
    config.drain_rate_percent_per_tick = 0.10f;
    config.source_drop_tick = 1000u;
    config.source_restore_tick = 1001u;
    config.source_available_at_boot = true;
    config.force_high_switch_on = true;
    return config;
}

static const char *state_name(fw_state_t state)
{
    switch (state) {
        case FW_STATE_BOOT:
            return "BOOT";
        case FW_STATE_IDLE:
            return "IDLE";
        case FW_STATE_FILLING:
            return "FILLING";
        case FW_STATE_FULL:
            return "FULL";
        case FW_STATE_MANUAL:
            return "MANUAL";
        case FW_STATE_FAULT:
            return "FAULT";
        default:
            return "UNKNOWN";
    }
}

static void print_event_log(const fw_event_log_t *log)
{
    size_t i;

    printf("\nEvent log:\n");
    for (i = 0u; i < fw_event_log_count(log); ++i) {
        const fw_event_t *event = fw_event_log_get(log, i);
        printf("  t=%03u  %-14s data=0x%02x\n",
               (unsigned int) event->tick,
               fw_event_code_name(event->code),
               (unsigned int) event->data);
    }
}

static void run_scenario(const char *name, fw_sim_config_t sim_config, uint32_t ticks)
{
    fw_controller_t controller;
    fw_controller_config_t config = default_controller_config();
    fw_sim_t sim;
    fw_sim_hal_ctx_t hal_ctx;
    fw_hal_t hal;
    uint32_t tick;

    printf("\n=== Scenario: %s ===\n", name);

    fw_controller_init(&controller, &config);
    fw_sim_init(&sim, &sim_config);
    hal_ctx.sim = &sim;
    hal = fw_sim_make_hal(&hal_ctx);

    printf("tick | raw  filt  src low high | state    | pump valve alarm | faults\n");
    printf("-----+-------------------------+----------+------------------+-------\n");

    for (tick = 0u; tick < ticks; ++tick) {
        fw_sensor_frame_t sensor = fw_sim_advance(&sim, tick);
        fw_command_t command = {0};

        if (strcmp(name, "fault_recovery") == 0) {
            command.auto_enabled = true;
            if (tick == 40u) {
                command.acknowledge_fault = true;
            }
            if (tick == 70u) {
                command.manual_start = true;
            }
            if (tick == 76u) {
                command.manual_stop = true;
            }
        } else if (strcmp(name, "sensor_fault") == 0) {
            command.auto_enabled = true;
        } else {
            command.auto_enabled = true;
        }

        fw_controller_step(&controller, &sensor, &command);
        fw_hal_apply(&hal, fw_controller_output(&controller));

        if (tick % 4u == 0u || fw_controller_faults(&controller) != 0u || tick + 1u == ticks) {
            const fw_output_t *output = fw_controller_output(&controller);

            printf("%03u  | %4.1f %5.1f  %3s  %3s  %4s | %-8s |  %3s  %4s  %4s | 0x%02x\n",
                   (unsigned int) tick,
                   sensor.raw_level_percent,
                   fw_controller_filtered_level(&controller),
                   sensor.source_available ? "yes" : "no",
                   sensor.low_level_switch ? "yes" : "no",
                   sensor.high_level_switch ? "yes" : "no",
                   state_name(fw_controller_state(&controller)),
                   output->pump_on ? "on" : "off",
                   output->inlet_valve_on ? "on" : "off",
                   output->alarm_on ? "on" : "off",
                   (unsigned int) fw_controller_faults(&controller));
        }
    }

    print_event_log(fw_controller_log(&controller));
}

int main(void)
{
    run_scenario("normal_fill", scenario_normal_fill(), 52u);
    run_scenario("fault_recovery", scenario_fault_recovery(), 90u);
    run_scenario("sensor_fault", scenario_sensor_fault(), 16u);
    return 0;
}
