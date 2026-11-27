#include "frmewrk/veml7700.h"

#ifdef __VEML7700__

#include <stddef.h>

#define VEML7700_REG_CONFIGURATION 0x00u
#define VEML7700_REG_ALS_DATA 0x04u
#define VEML7700_REG_WHITE_DATA 0x05u
#define VEML7700_SHUTDOWN 0x0001u
#define VEML7700_READY_MARGIN_MS 5u

static bool write_configuration(veml7700_t *sensor, uint16_t value)
{
    const uint8_t data[2] = {(uint8_t)value, (uint8_t)(value >> 8)};
    return sensor->write(sensor->bus_context, VEML7700_I2C_ADDRESS,
                         VEML7700_REG_CONFIGURATION, data, sizeof(data));
}

bool veml7700_init(veml7700_t *sensor,
                   veml7700_integration_t integration, veml7700_gain_t gain,
                   i2c_register_read_fn read, i2c_register_write_fn write,
                   void *bus_context)
{
    if (sensor == NULL) {
        return false;
    }
    sensor->initialized = false;
    if (integration < VEML7700_INTEGRATION_100_MS ||
        integration > VEML7700_INTEGRATION_25_MS ||
        gain < VEML7700_GAIN_1X || gain > VEML7700_GAIN_1_4X ||
        read == NULL || write == NULL) {
        return false;
    }

    static const uint16_t integration_ms[] = {
        100u, 200u, 400u, 800u, 50u, 25u
    };
    static const uint8_t integration_code[] = {0u, 1u, 2u, 3u, 8u, 12u};
    uint16_t gain_numerator;
    uint16_t gain_denominator;
    switch (gain) {
    case VEML7700_GAIN_1X:
        gain_numerator = 1u;
        gain_denominator = 1u;
        break;
    case VEML7700_GAIN_2X:
        gain_numerator = 1u;
        gain_denominator = 2u;
        break;
    case VEML7700_GAIN_1_8X:
        gain_numerator = 8u;
        gain_denominator = 1u;
        break;
    case VEML7700_GAIN_1_4X:
        gain_numerator = 4u;
        gain_denominator = 1u;
        break;
    default:
        return false;
    }

    *sensor = (veml7700_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .integration_ms = integration_ms[integration],
        .gain_numerator = gain_numerator,
        .gain_denominator = gain_denominator,
        .configuration = (uint16_t)(((uint16_t)gain << 11) |
                                    ((uint16_t)integration_code[integration]
                                     << 4) |
                                    VEML7700_SHUTDOWN),
        .integration = integration,
        .state = VEML7700_IDLE
    };

    if (!write_configuration(sensor, sensor->configuration)) {
        return false;
    }
    sensor->initialized = true;
    return true;
}

bool veml7700_start_measurement(veml7700_t *sensor, uint32_t now_ms)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->state != VEML7700_IDLE ||
        !write_configuration(sensor,
                             (uint16_t)(sensor->configuration &
                                        (uint16_t)~VEML7700_SHUTDOWN))) {
        return false;
    }

    sensor->ready_at_ms =
        now_ms + sensor->integration_ms + VEML7700_READY_MARGIN_MS;
    sensor->state = VEML7700_INTEGRATING;
    return true;
}

static uint32_t calculate_illuminance(const veml7700_t *sensor,
                                     uint16_t raw)
{
    const uint64_t numerator = (uint64_t)raw * 5760u *
        sensor->gain_numerator;
    const uint64_t denominator =
        (uint64_t)sensor->integration_ms * sensor->gain_denominator;
    return (uint32_t)((numerator + denominator / 2u) / denominator);
}

veml7700_poll_result_t veml7700_poll(veml7700_t *sensor, uint32_t now_ms,
                                     veml7700_sample_t *sample)
{
    if (sensor == NULL || !sensor->initialized || sample == NULL ||
        sensor->state != VEML7700_INTEGRATING) {
        return VEML7700_POLL_ERROR;
    }
    if ((int32_t)(now_ms - sensor->ready_at_ms) < 0) {
        return VEML7700_POLL_PENDING;
    }

    uint8_t als_data[2];
    uint8_t white_data[2];
    if (!sensor->read(sensor->bus_context, VEML7700_I2C_ADDRESS,
                      VEML7700_REG_ALS_DATA, als_data, sizeof(als_data)) ||
        !sensor->read(sensor->bus_context, VEML7700_I2C_ADDRESS,
                      VEML7700_REG_WHITE_DATA, white_data,
                      sizeof(white_data))) {
        sensor->state = VEML7700_IDLE;
        return VEML7700_POLL_ERROR;
    }

    const uint16_t als_raw =
        (uint16_t)(((uint16_t)als_data[1] << 8) | als_data[0]);
    const uint16_t white_raw =
        (uint16_t)(((uint16_t)white_data[1] << 8) | white_data[0]);
    const bool saturated = als_raw == UINT16_MAX;
    const uint32_t illuminance = saturated
        ? 0u : calculate_illuminance(sensor, als_raw);

    sensor->state = VEML7700_IDLE;
    if (!write_configuration(sensor, sensor->configuration)) {
        return VEML7700_POLL_ERROR;
    }

    *sample = (veml7700_sample_t) {
        .als_raw = als_raw,
        .white_raw = white_raw,
        .illuminance_milli_lux = illuminance,
        .saturated = saturated
    };
    return VEML7700_POLL_READY;
}

#endif
