#ifndef FW_HAL_H
#define FW_HAL_H

#include "fw/common.h"

typedef void (*fw_set_line_fn)(bool value, void *ctx);

typedef struct {
    fw_set_line_fn set_pump;
    fw_set_line_fn set_valve;
    fw_set_line_fn set_alarm;
    void *ctx;
} fw_hal_t;

void fw_hal_apply(const fw_hal_t *hal, const fw_output_t *output);

#endif
