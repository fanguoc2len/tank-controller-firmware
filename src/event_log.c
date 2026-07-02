#include "fw/event_log.h"

void fw_event_log_init(fw_event_log_t *log)
{
    log->head = 0u;
    log->count = 0u;
}

void fw_event_log_push(fw_event_log_t *log, uint32_t tick, fw_event_code_t code, uint32_t data)
{
    size_t index = (log->head + log->count) % FW_EVENT_LOG_CAPACITY;

    log->entries[index].tick = tick;
    log->entries[index].code = code;
    log->entries[index].data = data;

    if (log->count == FW_EVENT_LOG_CAPACITY) {
        log->head = (log->head + 1u) % FW_EVENT_LOG_CAPACITY;
    } else {
        log->count++;
    }
}

size_t fw_event_log_count(const fw_event_log_t *log)
{
    return log->count;
}

const fw_event_t *fw_event_log_get(const fw_event_log_t *log, size_t index)
{
    size_t actual_index;

    if (index >= log->count) {
        return 0;
    }

    actual_index = (log->head + index) % FW_EVENT_LOG_CAPACITY;
    return &log->entries[actual_index];
}

const char *fw_event_code_name(fw_event_code_t code)
{
    switch (code) {
        case FW_EVENT_BOOT_COMPLETE:
            return "BOOT_COMPLETE";
        case FW_EVENT_IDLE_ENTERED:
            return "IDLE_ENTERED";
        case FW_EVENT_FILL_STARTED:
            return "FILL_STARTED";
        case FW_EVENT_TANK_FULL:
            return "TANK_FULL";
        case FW_EVENT_MANUAL_STARTED:
            return "MANUAL_STARTED";
        case FW_EVENT_FAULT_RAISED:
            return "FAULT_RAISED";
        case FW_EVENT_FAULT_CLEARED:
            return "FAULT_CLEARED";
        default:
            return "UNKNOWN";
    }
}
