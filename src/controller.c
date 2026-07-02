#include "fw/controller.h"

#include <string.h>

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

static void fw_log_state_transition(fw_controller_t *controller, uint32_t tick, fw_state_t state)
{
    switch (state) {
        case FW_STATE_IDLE:
            fw_event_log_push(&controller->event_log, tick, FW_EVENT_IDLE_ENTERED, 0u);
            break;
        case FW_STATE_FILLING:
            fw_event_log_push(&controller->event_log, tick, FW_EVENT_FILL_STARTED, 0u);
            break;
        case FW_STATE_FULL:
            fw_event_log_push(&controller->event_log, tick, FW_EVENT_TANK_FULL, 0u);
            break;
        case FW_STATE_MANUAL:
            fw_event_log_push(&controller->event_log, tick, FW_EVENT_MANUAL_STARTED, 0u);
            break;
        case FW_STATE_FAULT:
            fw_event_log_push(&controller->event_log, tick, FW_EVENT_FAULT_RAISED, controller->faults);
            break;
        default:
            break;
    }
}

static void fw_set_state(fw_controller_t *controller, uint32_t tick, fw_state_t new_state)
{
    if (controller->state == new_state) {
        return;
    }

    controller->state = new_state;
    fw_log_state_transition(controller, tick, new_state);
}

static void fw_raise_fault(fw_controller_t *controller, uint32_t tick, uint32_t fault_mask)
{
    if ((controller->faults & fault_mask) != 0u) {
        return;
    }

    controller->faults |= fault_mask;
    controller->output.pump_on = false;
    controller->output.inlet_valve_on = false;
    controller->output.alarm_on = true;
    fw_set_state(controller, tick, FW_STATE_FAULT);
}

static bool fw_sensor_mismatch(const fw_controller_t *controller, const fw_sensor_frame_t *sensor)
{
    float level = controller->filtered_level_percent;
    bool low_should_be_clear = level > controller->config.low_switch_trip_level_percent + 12.0f;
    bool high_should_be_clear = level < controller->config.high_switch_trip_level_percent - 18.0f;

    if (sensor->low_level_switch && sensor->high_level_switch) {
        return true;
    }
    if (low_should_be_clear && sensor->low_level_switch) {
        return true;
    }
    if (high_should_be_clear && sensor->high_level_switch) {
        return true;
    }
    return false;
}

static bool fw_full_condition(const fw_controller_t *controller, const fw_sensor_frame_t *sensor)
{
    return sensor->high_level_switch ||
           controller->filtered_level_percent >= controller->config.stop_fill_level_percent;
}

void fw_controller_init(fw_controller_t *controller, const fw_controller_config_t *config)
{
    memset(controller, 0, sizeof(*controller));
    controller->config = *config;
    controller->state = FW_STATE_BOOT;
    fw_moving_average_init(&controller->level_filter);
    fw_event_log_init(&controller->event_log);
}

void fw_controller_step(fw_controller_t *controller,
                        const fw_sensor_frame_t *sensor,
                        const fw_command_t *command)
{
    fw_command_t empty_command = {0};
    const fw_command_t *active_command = command ? command : &empty_command;

    controller->filtered_level_percent =
        fw_clamp_level(fw_moving_average_update(&controller->level_filter, sensor->raw_level_percent));

    if (!controller->boot_announced) {
        fw_event_log_push(&controller->event_log, sensor->tick, FW_EVENT_BOOT_COMPLETE, 0u);
        controller->boot_announced = true;
        fw_set_state(controller, sensor->tick, FW_STATE_IDLE);
    }

    if (active_command->acknowledge_fault && controller->faults != FW_FAULT_NONE) {
        controller->faults = FW_FAULT_NONE;
        controller->dry_run_ticks = 0u;
        controller->mismatch_ticks = 0u;
        controller->manual_mode = false;
        controller->output.alarm_on = false;
        fw_event_log_push(&controller->event_log, sensor->tick, FW_EVENT_FAULT_CLEARED, 0u);
        fw_set_state(controller, sensor->tick, FW_STATE_IDLE);
    }

    if (fw_sensor_mismatch(controller, sensor)) {
        controller->mismatch_ticks++;
        if (controller->mismatch_ticks >= controller->config.sensor_mismatch_timeout_ticks) {
            fw_raise_fault(controller, sensor->tick, FW_FAULT_SENSOR_MISMATCH);
        }
    } else {
        controller->mismatch_ticks = 0u;
    }

    if (active_command->manual_stop) {
        controller->manual_mode = false;
        if (controller->faults == FW_FAULT_NONE) {
            fw_set_state(controller, sensor->tick, FW_STATE_IDLE);
        }
    }
    if (active_command->manual_start && controller->faults == FW_FAULT_NONE) {
        controller->manual_mode = true;
        fw_set_state(controller, sensor->tick, FW_STATE_MANUAL);
    }

    if (controller->faults != FW_FAULT_NONE) {
        controller->output.pump_on = false;
        controller->output.inlet_valve_on = false;
        controller->output.alarm_on = true;
        return;
    }

    controller->output.alarm_on = false;

    if (controller->manual_mode) {
        controller->output.pump_on = true;
        controller->output.inlet_valve_on = true;
        if (!sensor->source_available) {
            controller->dry_run_ticks++;
            if (controller->dry_run_ticks >= controller->config.dry_run_timeout_ticks) {
                fw_raise_fault(controller, sensor->tick, FW_FAULT_DRY_RUN);
            }
        } else {
            controller->dry_run_ticks = 0u;
        }
        return;
    }

    if (!active_command->auto_enabled) {
        controller->output.pump_on = false;
        controller->output.inlet_valve_on = false;
        controller->dry_run_ticks = 0u;
        fw_set_state(controller, sensor->tick, FW_STATE_IDLE);
        return;
    }

    if (controller->state == FW_STATE_FULL &&
        !sensor->high_level_switch &&
        controller->filtered_level_percent <= controller->config.full_rearm_level_percent) {
        fw_set_state(controller, sensor->tick, FW_STATE_IDLE);
    }

    if (controller->state == FW_STATE_IDLE && fw_full_condition(controller, sensor)) {
        controller->output.pump_on = false;
        controller->output.inlet_valve_on = false;
        controller->dry_run_ticks = 0u;
        fw_set_state(controller, sensor->tick, FW_STATE_FULL);
        return;
    }

    if (controller->state == FW_STATE_IDLE &&
        controller->filtered_level_percent <= controller->config.start_fill_level_percent &&
        !sensor->high_level_switch) {
        fw_set_state(controller, sensor->tick, FW_STATE_FILLING);
    }

    if (controller->state == FW_STATE_FILLING) {
        controller->output.pump_on = true;
        controller->output.inlet_valve_on = true;

        if (!sensor->source_available) {
            controller->dry_run_ticks++;
            if (controller->dry_run_ticks >= controller->config.dry_run_timeout_ticks) {
                fw_raise_fault(controller, sensor->tick, FW_FAULT_DRY_RUN);
                return;
            }
        } else {
            controller->dry_run_ticks = 0u;
        }

        if (fw_full_condition(controller, sensor)) {
            controller->output.pump_on = false;
            controller->output.inlet_valve_on = false;
            controller->dry_run_ticks = 0u;
            fw_set_state(controller, sensor->tick, FW_STATE_FULL);
        }
        return;
    }

    controller->output.pump_on = false;
    controller->output.inlet_valve_on = false;
    controller->dry_run_ticks = 0u;

    if (controller->state == FW_STATE_FULL || fw_full_condition(controller, sensor)) {
        fw_set_state(controller, sensor->tick, FW_STATE_FULL);
    } else {
        fw_set_state(controller, sensor->tick, FW_STATE_IDLE);
    }
}

fw_state_t fw_controller_state(const fw_controller_t *controller)
{
    return controller->state;
}

uint32_t fw_controller_faults(const fw_controller_t *controller)
{
    return controller->faults;
}

float fw_controller_filtered_level(const fw_controller_t *controller)
{
    return controller->filtered_level_percent;
}

const fw_output_t *fw_controller_output(const fw_controller_t *controller)
{
    return &controller->output;
}

const fw_event_log_t *fw_controller_log(const fw_controller_t *controller)
{
    return &controller->event_log;
}
