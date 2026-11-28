#ifndef FRMEWRK_PICO_I2C_H
#define FRMEWRK_PICO_I2C_H

#include "frmewrk/config.h"

#if defined(__PICO__) && (defined(__ds1307__) || defined(__ds3231__) || \
                          defined(__BMP280__) || defined(__BME280__) || \
                          defined(__BMP085__) || defined(__BMP180__) || \
                          defined(__BH1750__) || defined(__TSL2591__) || \
                          defined(__VEML7700__) || defined(__SHT__) || \
                          defined(__PN532__) || \
                          defined(__ADXL345__) || defined(__MPU6050__) || \
                          defined(__BNO055__) || defined(__2xC256__) || \
                          defined(__MB85RC256V__))

#include "hardware/i2c.h"

#include <stdbool.h>
#include <stdint.h>

#define PICO_I2C_MAX_REGISTER_DATA 32u

typedef struct {
    i2c_inst_t *instance;
    uint32_t timeout_us;
} pico_i2c_bus_t;

bool pico_i2c_bus_init(pico_i2c_bus_t *bus, i2c_inst_t *instance,
                       uint sda_pin, uint scl_pin, uint32_t baud_rate,
                       uint32_t timeout_us);
bool pico_i2c_read_registers(void *context, uint8_t address, uint8_t reg,
                             uint8_t *data, uint8_t length);
bool pico_i2c_write_registers(void *context, uint8_t address, uint8_t reg,
                              const uint8_t *data, uint8_t length);
bool pico_i2c_read_raw(void *context, uint8_t address, uint8_t *data,
                       uint8_t length);
bool pico_i2c_write_raw(void *context, uint8_t address, const uint8_t *data,
                        uint8_t length);

#endif

#endif
