#include "fw/filter.h"

void fw_moving_average_init(fw_moving_average_t *filter)
{
    size_t i;

    filter->head = 0u;
    filter->count = 0u;
    filter->sum = 0.0f;
    for (i = 0; i < FW_MOVING_AVERAGE_CAPACITY; ++i) {
        filter->samples[i] = 0.0f;
    }
}

float fw_moving_average_update(fw_moving_average_t *filter, float sample)
{
    if (filter->count == FW_MOVING_AVERAGE_CAPACITY) {
        filter->sum -= filter->samples[filter->head];
    } else {
        filter->count++;
    }

    filter->samples[filter->head] = sample;
    filter->sum += sample;
    filter->head = (filter->head + 1u) % FW_MOVING_AVERAGE_CAPACITY;
    return filter->sum / (float) filter->count;
}
