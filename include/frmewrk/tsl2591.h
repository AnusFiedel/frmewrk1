#ifndef FRMEWRK_TSL2591_H
#define FRMEWRK_TSL2591_H

#include "frmewrk/config.h"

#ifdef __TSL2591__

#include "frmewrk/i2c_registers.h"

#include <stdbool.h>
#include <stdint.h>

#define TSL2591_I2C_ADDRESS 0x29u

typedef enum {
    TSL2591_INTEGRATION_100_MS,
    TSL2591_INTEGRATION_200_MS,
    TSL2591_INTEGRATION_300_MS,
    TSL2591_INTEGRATION_400_MS,
    TSL2591_INTEGRATION_500_MS,
    TSL2591_INTEGRATION_600_MS
} tsl2591_integration_t;

typedef enum {
    TSL2591_GAIN_1X,
    TSL2591_GAIN_25X,
    TSL2591_GAIN_428X,
    TSL2591_GAIN_9876X
} tsl2591_gain_t;

typedef enum {
    TSL2591_POLL_ERROR = -1,
    TSL2591_POLL_PENDING = 0,
    TSL2591_POLL_READY = 1
} tsl2591_poll_result_t;

typedef enum {
    TSL2591_IDLE,
    TSL2591_POWERING,
    TSL2591_INTEGRATING
} tsl2591_state_t;

typedef struct {
    uint16_t full_spectrum;
    uint16_t infrared;
    uint32_t illuminance_milli_lux;
    bool saturated;
} tsl2591_sample_t;

typedef struct {
    i2c_register_read_fn read;
    i2c_register_write_fn write;
    void *bus_context;
    uint32_t ready_at_ms;
    uint16_t integration_ms;
    uint16_t gain;
    tsl2591_integration_t integration;
    tsl2591_state_t state;
    bool initialized;
} tsl2591_t;

bool tsl2591_init(tsl2591_t *sensor,
                  tsl2591_integration_t integration, tsl2591_gain_t gain,
                  i2c_register_read_fn read, i2c_register_write_fn write,
                  void *bus_context);
bool tsl2591_start_measurement(tsl2591_t *sensor, uint32_t now_ms);
tsl2591_poll_result_t tsl2591_poll(tsl2591_t *sensor, uint32_t now_ms,
                                   tsl2591_sample_t *sample);

#endif

#endif
