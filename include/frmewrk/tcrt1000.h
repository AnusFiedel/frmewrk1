#ifndef FRMEWRK_TCRT1000_H
#define FRMEWRK_TCRT1000_H

#include "frmewrk/config.h"

#ifdef __TCRT1000__

#include "frmewrk/adc_sensor.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    adc_sensor_config_t adc;
    uint16_t adc_reference_mv;
    uint16_t dark_level_mv;
    uint16_t bright_level_mv;
} tcrt1000_config_t;

typedef struct {
    uint16_t raw;
    uint16_t millivolts;
    uint16_t reflectance_percent_x100;
    bool saturated;
} tcrt1000_sample_t;

typedef struct {
    adc_sensor_t adc;
    tcrt1000_config_t config;
    bool initialized;
} tcrt1000_t;

bool tcrt1000_init(tcrt1000_t *sensor, const tcrt1000_config_t *config);
bool tcrt1000_read_sample(tcrt1000_t *sensor, tcrt1000_sample_t *sample);

#endif

#endif
