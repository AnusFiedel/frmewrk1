#include "frmewrk/bmp180.h"

#if defined(__BMP085__) || defined(__BMP180__)

#include <stddef.h>

#define BMP180_I2C_ADDRESS 0x77u
#define BMP180_REG_CALIBRATION 0xaau
#define BMP180_REG_CHIP_ID 0xd0u
#define BMP180_REG_CONTROL 0xf4u
#define BMP180_REG_DATA 0xf6u
#define BMP180_ID 0x55u
#define BMP180_COMMAND_TEMPERATURE 0x2eu
#define BMP180_COMMAND_PRESSURE 0x34u

static uint16_t read_u16_be(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] << 8) | data[1];
}

static int16_t read_i16_be(const uint8_t *data)
{
    const uint16_t raw = read_u16_be(data);
    return raw <= INT16_MAX ? (int16_t)raw
                            : (int16_t)((int32_t)raw - 65536);
}

bool bmp180_init(bmp180_t *sensor, i2c_register_read_fn read,
                 i2c_register_write_fn write, void *bus_context)
{
    uint8_t chip_id;
    uint8_t raw[22];

    if (sensor == NULL || read == NULL || write == NULL ||
        !read(bus_context, BMP180_I2C_ADDRESS, BMP180_REG_CHIP_ID, &chip_id, 1u) ||
        chip_id != BMP180_ID ||
        !read(bus_context, BMP180_I2C_ADDRESS, BMP180_REG_CALIBRATION,
              raw, (uint8_t)sizeof(raw))) {
        return false;
    }

    *sensor = (bmp180_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .state = BMP180_IDLE
    };
    bmp180_calibration_t *cal = &sensor->calibration;
    cal->ac1 = read_i16_be(&raw[0]);
    cal->ac2 = read_i16_be(&raw[2]);
    cal->ac3 = read_i16_be(&raw[4]);
    cal->ac4 = read_u16_be(&raw[6]);
    cal->ac5 = read_u16_be(&raw[8]);
    cal->ac6 = read_u16_be(&raw[10]);
    cal->b1 = read_i16_be(&raw[12]);
    cal->b2 = read_i16_be(&raw[14]);
    cal->mb = read_i16_be(&raw[16]);
    cal->mc = read_i16_be(&raw[18]);
    cal->md = read_i16_be(&raw[20]);

    return cal->ac4 != 0u;
}

bool bmp180_start_measurement(bmp180_t *sensor, uint8_t oversampling,
                              uint32_t now_ms)
{
    const uint8_t command = BMP180_COMMAND_TEMPERATURE;

    if (sensor == NULL || sensor->state != BMP180_IDLE || oversampling > 3u ||
        !sensor->write(sensor->bus_context, BMP180_I2C_ADDRESS,
                       BMP180_REG_CONTROL, &command, 1u)) {
        return false;
    }

    sensor->oversampling = oversampling;
    sensor->ready_at_ms = now_ms + 5u;
    sensor->state = BMP180_WAIT_TEMPERATURE;
    return true;
}

static bool deadline_reached(uint32_t now_ms, uint32_t deadline_ms)
{
    return now_ms == deadline_ms ||
        (uint32_t)(now_ms - deadline_ms) < UINT32_C(0x80000000);
}

static uint32_t pressure_conversion_delay_ms(uint8_t oversampling)
{
    static const uint8_t delay_ms[4] = {5u, 8u, 14u, 26u};
    return delay_ms[oversampling];
}

static bool compensate(const bmp180_t *sensor, uint16_t uncompensated_temperature,
                       uint32_t uncompensated_pressure, bmp180_sample_t *sample)
{
    const bmp180_calibration_t *cal = &sensor->calibration;
    const int64_t x1 = (((int64_t)uncompensated_temperature - cal->ac6) *
                        cal->ac5) >> 15;
    const int64_t denominator = x1 + cal->md;
    if (denominator == 0) {
        return false;
    }
    const int64_t x2 = ((int64_t)cal->mc * 2048) / denominator;
    const int64_t b5 = x1 + x2;
    const int64_t temperature_tenths = (b5 + 8) >> 4;
    if (temperature_tenths < -400 || temperature_tenths > 850) {
        return false;
    }

    const int64_t b6 = b5 - 4000;
    const int64_t b6_squared = (b6 * b6) >> 12;
    const int64_t x1_pressure = ((int64_t)cal->b2 * b6_squared) >> 11;
    const int64_t x2_pressure = ((int64_t)cal->ac2 * b6) >> 11;
    const int64_t x3_pressure = x1_pressure + x2_pressure;
    const int64_t b3 = ((((int64_t)cal->ac1 * 4 + x3_pressure) *
                          (INT64_C(1) << sensor->oversampling)) + 2) >> 2;

    const int64_t x1_b4 = ((int64_t)cal->ac3 * b6) >> 13;
    const int64_t x2_b4 = ((int64_t)cal->b1 * b6_squared) >> 16;
    const int64_t x3_b4 = (x1_b4 + x2_b4 + 2) >> 2;
    const int64_t b4 = ((int64_t)cal->ac4 * (x3_b4 + 32768)) >> 15;
    if (b4 <= 0) {
        return false;
    }

    const int64_t pressure_delta = (int64_t)uncompensated_pressure - b3;
    if (pressure_delta < 0) {
        return false;
    }
    const int64_t b7 = pressure_delta * (50000u >> sensor->oversampling);
    int64_t pressure = b7 < INT64_C(0x80000000)
        ? (b7 * 2) / b4
        : (b7 / b4) * 2;
    if (pressure < 0 || pressure > 2000000) {
        return false;
    }

    const int64_t pressure_x1 = ((pressure >> 8) * (pressure >> 8) * 3038) >> 16;
    const int64_t pressure_x2 = (-7357 * pressure) >> 16;
    pressure += (pressure_x1 + pressure_x2 + 3791) >> 4;
    if (pressure < 0 || pressure > UINT32_MAX) {
        return false;
    }

    sample->temperature_centi_c = (int32_t)(temperature_tenths * 10);
    sample->pressure_pa = (uint32_t)pressure;
    return true;
}

bmp180_poll_result_t bmp180_poll(bmp180_t *sensor, uint32_t now_ms,
                                 bmp180_sample_t *sample)
{
    if (sensor == NULL || sample == NULL || sensor->state == BMP180_IDLE) {
        return BMP180_POLL_ERROR;
    }
    if (!deadline_reached(now_ms, sensor->ready_at_ms)) {
        return BMP180_POLL_PENDING;
    }

    if (sensor->state == BMP180_WAIT_TEMPERATURE) {
        uint8_t raw[2];
        const uint8_t command = (uint8_t)(BMP180_COMMAND_PRESSURE +
            (sensor->oversampling << 6));
        if (!sensor->read(sensor->bus_context, BMP180_I2C_ADDRESS,
                          BMP180_REG_DATA, raw, (uint8_t)sizeof(raw)) ||
            !sensor->write(sensor->bus_context, BMP180_I2C_ADDRESS,
                           BMP180_REG_CONTROL, &command, 1u)) {
            sensor->state = BMP180_IDLE;
            return BMP180_POLL_ERROR;
        }
        sensor->uncompensated_temperature = read_u16_be(raw);
        sensor->ready_at_ms = now_ms +
            pressure_conversion_delay_ms(sensor->oversampling);
        sensor->state = BMP180_WAIT_PRESSURE;
        return BMP180_POLL_PENDING;
    }

    uint8_t raw[3];
    if (!sensor->read(sensor->bus_context, BMP180_I2C_ADDRESS, BMP180_REG_DATA,
                      raw, (uint8_t)sizeof(raw))) {
        sensor->state = BMP180_IDLE;
        return BMP180_POLL_ERROR;
    }

    const uint32_t raw_pressure = ((uint32_t)raw[0] << 16) |
        ((uint32_t)raw[1] << 8) | raw[2];
    const uint32_t uncompensated_pressure =
        raw_pressure >> (8u - sensor->oversampling);
    sensor->state = BMP180_IDLE;
    return compensate(sensor, sensor->uncompensated_temperature,
                      uncompensated_pressure, sample)
        ? BMP180_POLL_READY : BMP180_POLL_ERROR;
}

#endif
