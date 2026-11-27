#ifndef FRMEWRK_I2C_REGISTERS_H
#define FRMEWRK_I2C_REGISTERS_H

#include <stdbool.h>
#include <stdint.h>

typedef bool (*i2c_register_read_fn)(void *context, uint8_t address,
                                     uint8_t reg, uint8_t *data,
                                     uint8_t length);
typedef bool (*i2c_register_write_fn)(void *context, uint8_t address,
                                      uint8_t reg, const uint8_t *data,
                                      uint8_t length);
typedef bool (*i2c_raw_read_fn)(void *context, uint8_t address,
                                uint8_t *data, uint8_t length);
typedef bool (*i2c_raw_write_fn)(void *context, uint8_t address,
                                 const uint8_t *data, uint8_t length);

#endif
