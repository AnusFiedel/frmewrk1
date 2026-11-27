#include "frmewrk/temt6000.h"

#ifdef __TEMT6000__

#include <stddef.h>

bool temt6000_init(temt6000_t *sensor, const temt6000_config_t *config)
{
    if (sensor == NULL) {
        return false;
    }
    sensor->initialized = false;
    if (config == NULL || config->adc_reference_mv == 0u ||
        config->dark_offset_mv > config->adc_reference_mv ||
        config->millivolts_per_lux_x100 == 0u ||
        !adc_sensor_init(&sensor->adc, &config->adc)) {
        return false;
    }

    sensor->config = *config;
    sensor->initialized = true;
    return true;
}

bool temt6000_read_sample(temt6000_t *sensor, temt6000_sample_t *sample)
{
    if (sensor == NULL || !sensor->initialized || sample == NULL) {
        return false;
    }

    uint16_t raw;
    if (!adc_sensor_read_raw(&sensor->adc, &raw)) {
        return false;
    }

    const uint32_t voltage_numerator =
        (uint32_t)raw * sensor->config.adc_reference_mv;
    const uint16_t millivolts =
        (uint16_t)((voltage_numerator + 2047u) / 4095u);
    const uint16_t signal_mv =
        millivolts > sensor->config.dark_offset_mv
            ? millivolts - sensor->config.dark_offset_mv : 0u;
    const uint64_t lux_numerator = (uint64_t)signal_mv * 100000u;
    const uint64_t lux_milli =
        (lux_numerator +
         sensor->config.millivolts_per_lux_x100 / 2u) /
        sensor->config.millivolts_per_lux_x100;

    *sample = (temt6000_sample_t) {
        .raw = raw,
        .millivolts = millivolts,
        .illuminance_milli_lux = lux_milli > UINT32_MAX
            ? UINT32_MAX : (uint32_t)lux_milli,
        .saturated = raw == 4095u
    };
    return true;
}

#endif
