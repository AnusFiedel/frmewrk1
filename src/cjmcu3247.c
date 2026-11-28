#include "frmewrk/cjmcu3247.h"

#ifdef __CJMCU3247__

#include <stddef.h>

bool cjmcu3247_init(cjmcu3247_t *sensor,
                    cjmcu3247_adc_read_fn read, void *context,
                    uint32_t reference_milli_volt, uint32_t adc_max,
                    uint32_t shunt_milli_ohm)
{
    if (sensor == NULL || read == NULL ||
        reference_milli_volt == 0u || adc_max == 0u ||
        shunt_milli_ohm == 0u) {
        return false;
    }
    *sensor = (cjmcu3247_t) {
        .read = read,
        .context = context,
        .reference_milli_volt = reference_milli_volt,
        .adc_max = adc_max,
        .shunt_milli_ohm = shunt_milli_ohm
    };
    return true;
}

bool cjmcu3247_read_microamp(cjmcu3247_t *sensor,
                             uint32_t *current_microamp)
{
    if (sensor == NULL || current_microamp == NULL) {
        return false;
    }

    const uint32_t adc = sensor->read(sensor->context);
    if (adc > sensor->adc_max) {
        return false;
    }

    const uint64_t adc_milli_volt =
        ((uint64_t)adc * sensor->reference_milli_volt +
         sensor->adc_max / 2u) / sensor->adc_max;
    const uint64_t current =
        adc_milli_volt * UINT64_C(1000000) /
        sensor->shunt_milli_ohm;
    if (current > UINT32_MAX) {
        return false;
    }
    *current_microamp = (uint32_t)current;
    return true;
}

#endif
