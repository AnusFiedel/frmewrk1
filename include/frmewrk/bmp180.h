#ifndef FRMEWRK_BMP180_H
#define FRMEWRK_BMP180_H

#include "frmewrk/config.h"

#if defined(__BMP085__) || defined(__BMP180__)

#include "frmewrk/i2c_registers.h"

typedef enum {
    BMP180_POLL_ERROR = -1,
    BMP180_POLL_PENDING = 0,
    BMP180_POLL_READY = 1
} bmp180_poll_result_t;

typedef struct {
    int32_t temperature_centi_c;
    uint32_t pressure_pa;
} bmp180_sample_t;

typedef struct {
    int16_t ac1;
    int16_t ac2;
    int16_t ac3;
    uint16_t ac4;
    uint16_t ac5;
    uint16_t ac6;
    int16_t b1;
    int16_t b2;
    int16_t mb;
    int16_t mc;
    int16_t md;
} bmp180_calibration_t;

typedef enum {
    BMP180_IDLE,
    BMP180_WAIT_TEMPERATURE,
    BMP180_WAIT_PRESSURE
} bmp180_state_t;

typedef struct {
    i2c_register_read_fn read;
    i2c_register_write_fn write;
    void *bus_context;
    bmp180_calibration_t calibration;
    bmp180_state_t state;
    uint8_t oversampling;
    uint16_t uncompensated_temperature;
    uint32_t ready_at_ms;
} bmp180_t;

bool bmp180_init(bmp180_t *sensor, i2c_register_read_fn read,
                 i2c_register_write_fn write, void *bus_context);
bool bmp180_start_measurement(bmp180_t *sensor, uint8_t oversampling,
                              uint32_t now_ms);
bmp180_poll_result_t bmp180_poll(bmp180_t *sensor, uint32_t now_ms,
                                 bmp180_sample_t *sample);

#endif

#endif
