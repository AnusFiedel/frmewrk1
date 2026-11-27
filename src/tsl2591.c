#include "frmewrk/tsl2591.h"

#ifdef __TSL2591__

#include <stddef.h>

#define TSL2591_REG_ENABLE 0x00u
#define TSL2591_REG_INTEGRATION 0x01u
#define TSL2591_REG_ID 0x12u
#define TSL2591_REG_FULL_SPECTRUM 0x14u
#define TSL2591_REG_INFRARED 0x16u
#define TSL2591_REG_GAIN 0x0au
#define TSL2591_COMMAND 0xa0u
#define TSL2591_EXPECTED_ID 0x50u
#define TSL2591_ENABLE_POWER 0x01u
#define TSL2591_ENABLE_ALS 0x02u
#define TSL2591_POWER_UP_TIME_MS 3u
#define TSL2591_SATURATION_100_MS 36863u
#define TSL2591_SATURATION_OTHER 65535u

static bool read_registers(tsl2591_t *sensor, uint8_t reg,
                           uint8_t *data, uint8_t length)
{
    return sensor->read(sensor->bus_context, TSL2591_I2C_ADDRESS,
                        (uint8_t)(TSL2591_COMMAND | reg), data, length);
}

static bool write_register(tsl2591_t *sensor, uint8_t reg, uint8_t value)
{
    return sensor->write(sensor->bus_context, TSL2591_I2C_ADDRESS,
                         (uint8_t)(TSL2591_COMMAND | reg), &value, 1u);
}

bool tsl2591_init(tsl2591_t *sensor,
                  tsl2591_integration_t integration, tsl2591_gain_t gain,
                  i2c_register_read_fn read, i2c_register_write_fn write,
                  void *bus_context)
{
    if (sensor == NULL) {
        return false;
    }
    sensor->initialized = false;
    if (integration < TSL2591_INTEGRATION_100_MS ||
        integration > TSL2591_INTEGRATION_600_MS ||
        gain < TSL2591_GAIN_1X || gain > TSL2591_GAIN_9876X ||
        read == NULL || write == NULL) {
        return false;
    }

    uint8_t chip_id;
    if (!read(bus_context, TSL2591_I2C_ADDRESS,
              (uint8_t)(TSL2591_COMMAND | TSL2591_REG_ID), &chip_id, 1u) ||
        chip_id != TSL2591_EXPECTED_ID) {
        return false;
    }

    const uint16_t integration_ms =
        (uint16_t)(100u * ((uint8_t)integration + 1u));
    const uint16_t gain_value = gain == TSL2591_GAIN_1X ? 1u :
        gain == TSL2591_GAIN_25X ? 25u :
        gain == TSL2591_GAIN_428X ? 428u : 9876u;
    *sensor = (tsl2591_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .integration_ms = integration_ms,
        .gain = gain_value,
        .integration = integration,
        .state = TSL2591_IDLE
    };

    if (!write_register(sensor, TSL2591_REG_INTEGRATION,
                        (uint8_t)integration) ||
        !write_register(sensor, TSL2591_REG_GAIN, (uint8_t)gain)) {
        return false;
    }
    sensor->initialized = true;
    return true;
}

bool tsl2591_start_measurement(tsl2591_t *sensor, uint32_t now_ms)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->state != TSL2591_IDLE ||
        !write_register(sensor, TSL2591_REG_ENABLE, TSL2591_ENABLE_POWER)) {
        return false;
    }

    sensor->ready_at_ms = now_ms + TSL2591_POWER_UP_TIME_MS;
    sensor->state = TSL2591_POWERING;
    return true;
}

static uint32_t calculate_illuminance(const tsl2591_t *sensor,
                                     uint16_t full, uint16_t infrared)
{
    const int64_t lux1_numerator =
        (int64_t)full * 100 - (int64_t)infrared * 164;
    const int64_t lux2_numerator =
        (int64_t)full * 59 - (int64_t)infrared * 86;
    const int64_t numerator =
        lux1_numerator > lux2_numerator
            ? lux1_numerator : lux2_numerator;
    if (numerator <= 0) {
        return 0u;
    }

    const uint64_t denominator =
        (uint64_t)sensor->integration_ms * sensor->gain;
    const uint64_t scaled = (uint64_t)numerator * 4080u;
    return (uint32_t)((scaled + denominator / 2u) / denominator);
}

tsl2591_poll_result_t tsl2591_poll(tsl2591_t *sensor, uint32_t now_ms,
                                   tsl2591_sample_t *sample)
{
    if (sensor == NULL || !sensor->initialized || sample == NULL ||
        sensor->state == TSL2591_IDLE) {
        return TSL2591_POLL_ERROR;
    }
    if ((int32_t)(now_ms - sensor->ready_at_ms) < 0) {
        return TSL2591_POLL_PENDING;
    }

    if (sensor->state == TSL2591_POWERING) {
        if (!write_register(sensor, TSL2591_REG_ENABLE,
                            TSL2591_ENABLE_POWER | TSL2591_ENABLE_ALS)) {
            sensor->state = TSL2591_IDLE;
            return TSL2591_POLL_ERROR;
        }
        sensor->ready_at_ms = now_ms + sensor->integration_ms;
        sensor->state = TSL2591_INTEGRATING;
        return TSL2591_POLL_PENDING;
    }

    uint8_t full_data[2];
    uint8_t infrared_data[2];
    if (!read_registers(sensor, TSL2591_REG_FULL_SPECTRUM,
                        full_data, sizeof(full_data)) ||
        !read_registers(sensor, TSL2591_REG_INFRARED,
                        infrared_data, sizeof(infrared_data))) {
        sensor->state = TSL2591_IDLE;
        return TSL2591_POLL_ERROR;
    }

    const uint16_t full =
        (uint16_t)(((uint16_t)full_data[1] << 8) | full_data[0]);
    const uint16_t infrared =
        (uint16_t)(((uint16_t)infrared_data[1] << 8) | infrared_data[0]);
    const uint16_t saturation_limit =
        sensor->integration_ms == 100u
            ? TSL2591_SATURATION_100_MS : TSL2591_SATURATION_OTHER;
    const bool saturated =
        full >= saturation_limit || infrared >= saturation_limit;
    const uint32_t illuminance = saturated
        ? 0u : calculate_illuminance(sensor, full, infrared);

    sensor->state = TSL2591_IDLE;
    if (!write_register(sensor, TSL2591_REG_ENABLE, TSL2591_ENABLE_POWER)) {
        return TSL2591_POLL_ERROR;
    }

    *sample = (tsl2591_sample_t) {
        .full_spectrum = full,
        .infrared = infrared,
        .illuminance_milli_lux = illuminance,
        .saturated = saturated
    };
    return TSL2591_POLL_READY;
}

#endif
