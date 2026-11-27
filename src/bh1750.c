#include "frmewrk/bh1750.h"

#ifdef __BH1750__

#include <stddef.h>

#define BH1750_COMMAND_POWER_ON 0x01u
#define BH1750_COMMAND_RESET 0x07u
#define BH1750_COMMAND_MTREG_HIGH 0x40u
#define BH1750_COMMAND_MTREG_LOW 0x60u
#define BH1750_COMMAND_ONE_TIME_LOW 0x23u
#define BH1750_COMMAND_ONE_TIME_HIGH 0x20u
#define BH1750_COMMAND_ONE_TIME_HIGH2 0x21u

static bool write_command(bh1750_t *sensor, uint8_t command)
{
    return sensor->write(sensor->bus_context, sensor->address, &command, 1u);
}

bool bh1750_init(bh1750_t *sensor, uint8_t address,
                 bh1750_resolution_t resolution, uint8_t mtreg,
                 i2c_raw_read_fn read, i2c_raw_write_fn write,
                 void *bus_context)
{
    if (sensor == NULL ||
        (address != BH1750_ADDRESS_LOW && address != BH1750_ADDRESS_HIGH) ||
        resolution < BH1750_RESOLUTION_LOW ||
        resolution > BH1750_RESOLUTION_HIGH2 ||
        mtreg < 31u || mtreg > 254u || read == NULL || write == NULL) {
        return false;
    }

    *sensor = (bh1750_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .address = address,
        .mtreg = mtreg,
        .resolution = resolution,
        .state = BH1750_IDLE
    };

    const uint8_t mtreg_high =
        (uint8_t)(BH1750_COMMAND_MTREG_HIGH | (mtreg >> 5));
    const uint8_t mtreg_low =
        (uint8_t)(BH1750_COMMAND_MTREG_LOW | (mtreg & 0x1fu));
    if (!write_command(sensor, BH1750_COMMAND_POWER_ON) ||
        !write_command(sensor, BH1750_COMMAND_RESET) ||
        !write_command(sensor, mtreg_high) ||
        !write_command(sensor, mtreg_low)) {
        return false;
    }

    sensor->initialized = true;
    return true;
}

bool bh1750_start_measurement(bh1750_t *sensor, uint32_t now_ms)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->state != BH1750_IDLE) {
        return false;
    }

    uint8_t command;
    uint32_t base_conversion_ms;
    switch (sensor->resolution) {
    case BH1750_RESOLUTION_LOW:
        command = BH1750_COMMAND_ONE_TIME_LOW;
        base_conversion_ms = 24u;
        break;
    case BH1750_RESOLUTION_HIGH:
        command = BH1750_COMMAND_ONE_TIME_HIGH;
        base_conversion_ms = 180u;
        break;
    case BH1750_RESOLUTION_HIGH2:
        command = BH1750_COMMAND_ONE_TIME_HIGH2;
        base_conversion_ms = 180u;
        break;
    default:
        return false;
    }

    if (!write_command(sensor, command)) {
        return false;
    }

    const uint32_t conversion_ms =
        (base_conversion_ms * sensor->mtreg + 68u) / 69u;
    sensor->ready_at_ms = now_ms + conversion_ms;
    sensor->state = BH1750_WAITING;
    return true;
}

bh1750_poll_result_t bh1750_poll(bh1750_t *sensor, uint32_t now_ms,
                                 bh1750_sample_t *sample)
{
    if (sensor == NULL || !sensor->initialized || sample == NULL ||
        sensor->state != BH1750_WAITING) {
        return BH1750_POLL_ERROR;
    }
    if ((int32_t)(now_ms - sensor->ready_at_ms) < 0) {
        return BH1750_POLL_PENDING;
    }

    uint8_t data[2];
    if (!sensor->read(sensor->bus_context, sensor->address, data,
                      (uint8_t)sizeof(data))) {
        sensor->state = BH1750_IDLE;
        return BH1750_POLL_ERROR;
    }

    const uint16_t raw =
        (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
    const uint64_t scale = sensor->resolution == BH1750_RESOLUTION_HIGH2
        ? 12u : 6u;
    const uint64_t denominator = scale * sensor->mtreg;
    const uint64_t numerator = (uint64_t)raw * 5000u * 69u;
    *sample = (bh1750_sample_t) {
        .raw = raw,
        .illuminance_milli_lux =
            (uint32_t)((numerator + denominator / 2u) / denominator)
    };
    sensor->state = BH1750_IDLE;
    return BH1750_POLL_READY;
}

#endif
