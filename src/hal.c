#include "fw/hal.h"

void fw_hal_apply(const fw_hal_t *hal, const fw_output_t *output)
{
    if (hal == 0 || output == 0) {
        return;
    }

    if (hal->set_pump != 0) {
        hal->set_pump(output->pump_on, hal->ctx);
    }
    if (hal->set_valve != 0) {
        hal->set_valve(output->inlet_valve_on, hal->ctx);
    }
    if (hal->set_alarm != 0) {
        hal->set_alarm(output->alarm_on, hal->ctx);
    }
}
