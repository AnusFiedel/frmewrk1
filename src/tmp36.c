#include "frmewrk/tmp36.h"

#ifdef __TMP36__

#include <stddef.h>

bool tmp36_init(tmp36_t *sensor, tmp36_adc_read_fn read, void *context,
                uint32_t supply_milli_volt, uint32_t adc_max)
{
    if (sensor == NULL || read == NULL ||
        supply_milli_volt == 0u || adc_max == 0u) {
        return false;
    }
    *sensor = (tmp36_t) {
        .read = read,
        .context = context,
        .supply_milli_volt = supply_milli_volt,
        .adc_max = adc_max
    };
    return true;
}

bool tmp36_read_centi_c(tmp36_t *sensor, int32_t *temperature_centi_c)
{
    if (sensor == NULL || temperature_centi_c == NULL) {
        return false;
    }

    const uint32_t adc = sensor->read(sensor->context);
    if (adc > sensor->adc_max) {
        return false;
    }
    const uint64_t milli_volt =
        ((uint64_t)adc * sensor->supply_milli_volt +
         sensor->adc_max / 2u) / sensor->adc_max;
    if (milli_volt < 500u) {
        return false;
    }

    const int64_t centi_c =
        (int64_t)((milli_volt - 500u) * 100u / 10u) - 0;
    *temperature_centi_c = (int32_t)centi_c;
    return true;
}

#endif
