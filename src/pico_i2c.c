#include "frmewrk/pico_i2c.h"

#if defined(__PICO__) && (defined(__ds1307__) || defined(__ds3231__) || \
                          defined(__BMP280__) || defined(__BME280__) || \
                          defined(__BMP085__) || defined(__BMP180__) || \
                          defined(__BH1750__) || defined(__TSL2591__) || \
                          defined(__VEML7700__) || defined(__SHT__) || \
                          defined(__PN532__) || \
                          defined(__ADXL345__) || defined(__MPU6050__) || \
                          defined(__BNO055__) || defined(__2xC256__) || \
                          defined(__MB85RC256V__))

#include "hardware/gpio.h"
#include "pico/time.h"

#include <stddef.h>

bool pico_i2c_bus_init(pico_i2c_bus_t *bus, i2c_inst_t *instance,
                       uint sda_pin, uint scl_pin, uint32_t baud_rate,
                       uint32_t timeout_us)
{
    if (bus == NULL || instance == NULL || sda_pin == scl_pin ||
        baud_rate == 0u || timeout_us == 0u) {
        return false;
    }

    bus->instance = instance;
    bus->timeout_us = timeout_us;
    if (i2c_init(instance, baud_rate) == 0u) {
        return false;
    }

    gpio_set_function(sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(sda_pin);
    gpio_pull_up(scl_pin);
    return true;
}

bool pico_i2c_read_registers(void *context, uint8_t address, uint8_t reg,
                             uint8_t *data, uint8_t length)
{
    pico_i2c_bus_t *bus = context;
    if (bus == NULL || bus->instance == NULL || data == NULL || length == 0u) {
        return false;
    }

    const absolute_time_t deadline = make_timeout_time_us(bus->timeout_us);
    if (i2c_write_blocking_until(bus->instance, address, &reg, 1u, true,
                                 deadline) != 1) {
        return false;
    }
    return i2c_read_blocking_until(bus->instance, address, data, length, false,
                                   deadline) == (int)length;
}

bool pico_i2c_write_registers(void *context, uint8_t address, uint8_t reg,
                              const uint8_t *data, uint8_t length)
{
    pico_i2c_bus_t *bus = context;
    uint8_t buffer[PICO_I2C_MAX_REGISTER_DATA + 1u];

    if (bus == NULL || bus->instance == NULL || data == NULL ||
        length == 0u || length > PICO_I2C_MAX_REGISTER_DATA) {
        return false;
    }

    buffer[0] = reg;
    for (uint8_t i = 0u; i < length; ++i) {
        buffer[i + 1u] = data[i];
    }
    return i2c_write_blocking_until(
        bus->instance, address, buffer, (size_t)length + 1u, false,
        make_timeout_time_us(bus->timeout_us)) == (int)length + 1;
}

bool pico_i2c_read_raw(void *context, uint8_t address, uint8_t *data,
                       uint8_t length)
{
    pico_i2c_bus_t *bus = context;
    if (bus == NULL || bus->instance == NULL || data == NULL || length == 0u) {
        return false;
    }

    return i2c_read_blocking_until(
        bus->instance, address, data, length, false,
        make_timeout_time_us(bus->timeout_us)) == (int)length;
}

bool pico_i2c_write_raw(void *context, uint8_t address, const uint8_t *data,
                        uint8_t length)
{
    pico_i2c_bus_t *bus = context;
    if (bus == NULL || bus->instance == NULL || data == NULL || length == 0u) {
        return false;
    }

    return i2c_write_blocking_until(
        bus->instance, address, data, length, false,
        make_timeout_time_us(bus->timeout_us)) == (int)length;
}

#endif
