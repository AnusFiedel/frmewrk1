#include "frmewrk/adc_sensor.h"

#ifdef __PICO__
#if defined(__ADC__) || defined(__GUVAS12SD__) || defined(__TEMT6000__) || \
    defined(__TCRT1000__)

#include "hardware/adc.h"
#include "pico/stdlib.h"

#include <stddef.h>

bool adc_sensor_init(adc_sensor_t *sensor,
                     const adc_sensor_config_t *config)
{
    if (sensor == NULL || config == NULL ||
        config->channel >= ADC_SENSOR_CHANNELS ||
        config->oversampling_count == 0u) {
        return false;
    }

    adc_init();
    adc_gpio_init(26u + config->channel);
    sensor->config = *config;
    return true;
}

bool adc_sensor_read_raw(adc_sensor_t *sensor, uint16_t *raw_average)
{
    if (sensor == NULL || raw_average == NULL ||
        sensor->config.channel >= ADC_SENSOR_CHANNELS ||
        sensor->config.oversampling_count == 0u) {
        return false;
    }

    adc_select_input(sensor->config.channel);
    uint32_t sum = 0u;
    for (uint16_t index = 0u;
         index < sensor->config.oversampling_count; ++index) {
        sum += adc_read();
        if (index + 1u < sensor->config.oversampling_count &&
            sensor->config.sample_delay_us != 0u) {
            busy_wait_us_32(sensor->config.sample_delay_us);
        }
    }

    *raw_average = (uint16_t)(sum / sensor->config.oversampling_count);
    return true;
}

#endif
#endif
