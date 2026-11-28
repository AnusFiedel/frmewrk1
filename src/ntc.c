#include "frmewrk/ntc.h"

#ifdef __NTC__

#include <math.h>
#include <stddef.h>

bool ntc_init(ntc_t *sensor, ntc_adc_read_fn read, void *context,
              ntc_type_t type, uint32_t adc_max, uint32_t beta,
              uint32_t nominal_celsius)
{
    if (sensor == NULL || read == NULL || type > NTC_20K ||
        adc_max == 0u || beta == 0u || nominal_celsius > 100u) {
        return false;
    }
    *sensor = (ntc_t) {
        .read = read,
        .context = context,
        .type = type,
        .adc_max = adc_max,
        .beta = beta,
        .nominal_celsius = nominal_celsius == 0u ? 25u : nominal_celsius
    };
    return true;
}

bool ntc_read_centi_c(ntc_t *sensor, int32_t *temperature_centi_c)
{
    if (sensor == NULL || temperature_centi_c == NULL) {
        return false;
    }

    const uint32_t adc = sensor->read(sensor->context);
    if (adc == 0u || adc >= sensor->adc_max) {
        return false;
    }

    const double fixed_ohm =
        sensor->type == NTC_10K ? 10000.0 : 20000.0;
    const double ratio =
        (double)adc / (double)sensor->adc_max;
    const double resistance =
        fixed_ohm * ratio / (1.0 - ratio);
    const double nominal_kelvin =
        (double)sensor->nominal_celsius + 273.15;
    const double kelvin =
        1.0 / ((1.0 / nominal_kelvin) +
               (log(resistance / fixed_ohm) / (double)sensor->beta));
    const double centi_c = (kelvin - 273.15) * 100.0;
    if (!isfinite(centi_c) || centi_c < -273150.0 ||
        centi_c > 100000.0) {
        return false;
    }
    *temperature_centi_c = (int32_t)(centi_c >= 0.0
        ? centi_c + 0.5 : centi_c - 0.5);
    return true;
}

#endif
