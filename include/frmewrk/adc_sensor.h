#ifndef FRMEWRK_ADC_SENSOR_H
#define FRMEWRK_ADC_SENSOR_H

#include "frmewrk/config.h"

#if defined(__ADC__) || defined(__GUVAS12SD__) || defined(__TEMT6000__) || \
    defined(__TCRT1000__)

#include <stdbool.h>
#include <stdint.h>

#define ADC_SENSOR_CHANNELS 4u

typedef struct {
    uint8_t channel;
    uint16_t oversampling_count;
    uint32_t sample_delay_us;
} adc_sensor_config_t;

typedef struct {
    adc_sensor_config_t config;
} adc_sensor_t;

bool adc_sensor_init(adc_sensor_t *sensor,
                     const adc_sensor_config_t *config);
bool adc_sensor_read_raw(adc_sensor_t *sensor, uint16_t *raw_average);

#endif

#endif
