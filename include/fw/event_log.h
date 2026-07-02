#ifndef FW_EVENT_LOG_H
#define FW_EVENT_LOG_H

#include <stddef.h>
#include <stdint.h>

#define FW_EVENT_LOG_CAPACITY 32u

typedef enum {
    FW_EVENT_BOOT_COMPLETE = 0,
    FW_EVENT_IDLE_ENTERED,
    FW_EVENT_FILL_STARTED,
    FW_EVENT_TANK_FULL,
    FW_EVENT_MANUAL_STARTED,
    FW_EVENT_FAULT_RAISED,
    FW_EVENT_FAULT_CLEARED
} fw_event_code_t;

typedef struct {
    uint32_t tick;
    fw_event_code_t code;
    uint32_t data;
} fw_event_t;

typedef struct {
    fw_event_t entries[FW_EVENT_LOG_CAPACITY];
    size_t head;
    size_t count;
} fw_event_log_t;

void fw_event_log_init(fw_event_log_t *log);
void fw_event_log_push(fw_event_log_t *log, uint32_t tick, fw_event_code_t code, uint32_t data);
size_t fw_event_log_count(const fw_event_log_t *log);
const fw_event_t *fw_event_log_get(const fw_event_log_t *log, size_t index);
const char *fw_event_code_name(fw_event_code_t code);

#endif
