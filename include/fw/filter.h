#ifndef FW_FILTER_H
#define FW_FILTER_H

#include <stddef.h>

#define FW_MOVING_AVERAGE_CAPACITY 8u

typedef struct {
    float samples[FW_MOVING_AVERAGE_CAPACITY];
    size_t head;
    size_t count;
    float sum;
} fw_moving_average_t;

void fw_moving_average_init(fw_moving_average_t *filter);
float fw_moving_average_update(fw_moving_average_t *filter, float sample);

#endif
