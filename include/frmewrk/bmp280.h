#ifndef FRMEWRK_BMP280_H
#define FRMEWRK_BMP280_H

#include "frmewrk/config.h"

#if defined(__BMP280__) || defined(__BME280__)

#include "frmewrk/i2c_registers.h"

typedef enum {
    BMP280_MODEL_BMP280,
    BMP280_MODEL_BME280
} bmp280_model_t;

typedef struct {
    int32_t temperature_centi_c;
    uint32_t pressure_pa;
    uint16_t humidity_percent_x100;
} bmp280_sample_t;

typedef struct {
    uint16_t t1;
    int16_t t2;
    int16_t t3;
    uint16_t p1;
    int16_t p2;
    int16_t p3;
    int16_t p4;
    int16_t p5;
    int16_t p6;
    int16_t p7;
    int16_t p8;
    int16_t p9;
    uint8_t h1;
    int16_t h2;
    uint8_t h3;
    int16_t h4;
    int16_t h5;
    int8_t h6;
} bmp280_calibration_t;

typedef struct {
    uint8_t address;
    bmp280_model_t model;
    i2c_register_read_fn read;
    i2c_register_write_fn write;
    void *bus_context;
    bmp280_calibration_t calibration;
    int32_t t_fine;
} bmp280_t;

/* address must be 0x76 or 0x77; the chip ID selects BMP280 versus BME280. */
bool bmp280_init(bmp280_t *sensor, uint8_t address,
                 i2c_register_read_fn read, i2c_register_write_fn write,
                 void *bus_context);

/* Returns temperature in 0.01 C, pressure in Pa, RH in 0.01 percent. */
bool bmp280_read_sample(bmp280_t *sensor, bmp280_sample_t *sample);

#endif

#endif
