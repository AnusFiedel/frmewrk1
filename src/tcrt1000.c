#include "frmewrk/tcrt1000.h"

#ifdef __TCRT1000__

#include <stddef.h>

bool tcrt1000_init(tcrt1000_t *sensor, const tcrt1000_config_t *config)
{
    if (sensor == NULL) {
        return false;
    }
    sensor->initialized = false;
    if (config == NULL || config->adc_reference_mv == 0u ||
        config->dark_level_mv > config->adc_reference_mv ||
        config->bright_level_mv > config->adc_reference_mv ||
        config->dark_level_mv == config->bright_level_mv ||
        !adc_sensor_init(&sensor->adc, &config->adc)) {
        return false;
    }

    sensor->config = *config;
    sensor->initialized = true;
    return true;
}

bool tcrt1000_read_sample(tcrt1000_t *sensor, tcrt1000_sample_t *sample)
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
    uint32_t reflectance;
    if (sensor->config.bright_level_mv > sensor->config.dark_level_mv) {
        const uint16_t span =
            sensor->config.bright_level_mv - sensor->config.dark_level_mv;
        const uint16_t signal = millivolts <= sensor->config.dark_level_mv
            ? 0u : (millivolts >= sensor->config.bright_level_mv
                ? span : millivolts - sensor->config.dark_level_mv);
        reflectance = ((uint32_t)signal * 10000u + span / 2u) / span;
    } else {
        const uint16_t span =
            sensor->config.dark_level_mv - sensor->config.bright_level_mv;
        const uint16_t signal = millivolts >= sensor->config.dark_level_mv
            ? 0u : (millivolts <= sensor->config.bright_level_mv
                ? span : sensor->config.dark_level_mv - millivolts);
        reflectance = ((uint32_t)signal * 10000u + span / 2u) / span;
    }

    *sample = (tcrt1000_sample_t) {
        .raw = raw,
        .millivolts = millivolts,
        .reflectance_percent_x100 = (uint16_t)reflectance,
        .saturated = raw == 4095u
    };
    return true;
}

#endif
