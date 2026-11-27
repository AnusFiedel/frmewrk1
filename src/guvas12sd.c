#include "frmewrk/guvas12sd.h"

#ifdef __GUVAS12SD__

#include <stddef.h>

bool guvas12sd_init(guvas12sd_t *sensor,
                    const guvas12sd_config_t *config)
{
    if (sensor == NULL) {
        return false;
    }
    sensor->initialized = false;
    if (config == NULL || config->adc_reference_mv == 0u ||
        config->dark_offset_mv > config->adc_reference_mv ||
        config->millivolts_per_uv_index == 0u ||
        !adc_sensor_init(&sensor->adc, &config->adc)) {
        return false;
    }

    sensor->config = *config;
    sensor->initialized = true;
    return true;
}

bool guvas12sd_read_sample(guvas12sd_t *sensor,
                           guvas12sd_sample_t *sample)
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
    const uint16_t uv_signal_mv =
        millivolts > sensor->config.dark_offset_mv
            ? millivolts - sensor->config.dark_offset_mv : 0u;
    const uint32_t uv_index_x100 =
        ((uint32_t)uv_signal_mv * 100u +
         sensor->config.millivolts_per_uv_index / 2u) /
        sensor->config.millivolts_per_uv_index;

    *sample = (guvas12sd_sample_t) {
        .raw = raw,
        .millivolts = millivolts,
        .uv_index_x100 = uv_index_x100
    };
    return true;
}

#endif
