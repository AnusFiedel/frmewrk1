#ifndef FRMEWRK_TEMT6000_H
#define FRMEWRK_TEMT6000_H

#include "frmewrk/config.h"

#ifdef __TEMT6000__

#include "frmewrk/adc_sensor.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    adc_sensor_config_t adc;
    uint16_t adc_reference_mv;
    uint16_t dark_offset_mv;
    uint16_t millivolts_per_lux_x100;
} temt6000_config_t;

typedef struct {
    uint16_t raw;
    uint16_t millivolts;
    uint32_t illuminance_milli_lux;
    bool saturated;
} temt6000_sample_t;

typedef struct {
    adc_sensor_t adc;
    temt6000_config_t config;
    bool initialized;
} temt6000_t;

bool temt6000_init(temt6000_t *sensor, const temt6000_config_t *config);
bool temt6000_read_sample(temt6000_t *sensor, temt6000_sample_t *sample);

#endif

#endif
