#include "frmewrk/sht.h"

#ifdef __SHT__

#include <stddef.h>

static bool is_sht2x(sht_model_t model)
{
    return model == SHT_MODEL_20 ||
        model == SHT_MODEL_21 ||
        model == SHT_MODEL_25;
}

static bool is_sht3x(sht_model_t model)
{
    return model == SHT_MODEL_30 ||
        model == SHT_MODEL_31 ||
        model == SHT_MODEL_35;
}

static bool crc8_valid(const uint8_t *data, uint8_t length,
                       uint8_t expected)
{
    uint8_t crc = 0xffu;
    for (uint8_t i = 0u; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            crc = (crc & 0x80u) != 0u
                ? (uint8_t)((crc << 1) ^ 0x31u)
                : (uint8_t)(crc << 1);
        }
    }
    return crc == expected;
}

static int32_t raw_temperature_centi(uint16_t raw)
{
    const int64_t numerator =
        (INT64_C(17572) * raw) - (INT64_C(4685) * INT64_C(65536));
    return (int32_t)((numerator + INT64_C(32768)) / INT64_C(65536));
}

static uint16_t raw_humidity_percent_x100(uint16_t raw)
{
    const int64_t value =
        (INT64_C(12500) * raw) - (INT64_C(600) * INT64_C(65536));
    const int64_t result =
        (value + INT64_C(32768)) / INT64_C(65536);
    if (result < 0) {
        return 0u;
    }
    if (result > 10000) {
        return 10000u;
    }
    return (uint16_t)result;
}

bool sht_init(sht_t *sensor, sht_model_t model, uint8_t address,
              i2c_raw_read_fn read, i2c_raw_write_fn write,
              void *bus_context)
{
    if (sensor == NULL || read == NULL || write == NULL ||
        (!is_sht2x(model) && !is_sht3x(model)) ||
        (is_sht2x(model) && address != SHT2X_ADDRESS) ||
        (is_sht3x(model) &&
         address != SHT3X_ADDRESS_LOW &&
         address != SHT3X_ADDRESS_HIGH)) {
        return false;
    }

    *sensor = (sht_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .address = address,
        .model = model,
        .state = SHT_STATE_IDLE
    };

    if (is_sht2x(model)) {
        const uint8_t soft_reset = 0xfeu;
        if (!write(bus_context, address, &soft_reset, 1u)) {
            return false;
        }
    } else {
        const uint8_t soft_reset[2] = {0x30u, 0xa2u};
        if (!write(bus_context, address, soft_reset,
                   (uint8_t)sizeof(soft_reset))) {
            return false;
        }
    }

    sensor->initialized = true;
    return true;
}

bool sht_start_measurement(sht_t *sensor, uint32_t now_ms)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->state != SHT_STATE_IDLE) {
        return false;
    }

    if (is_sht2x(sensor->model)) {
        const uint8_t command = 0xf3u;
        if (!sensor->write(sensor->bus_context, sensor->address,
                           &command, 1u)) {
            return false;
        }
        sensor->ready_at_ms = now_ms + 85u;
    } else {
        const uint8_t command[2] = {0x24u, 0x00u};
        if (!sensor->write(sensor->bus_context, sensor->address,
                           command, (uint8_t)sizeof(command))) {
            return false;
        }
        sensor->ready_at_ms = now_ms + 15u;
    }

    sensor->state = SHT_STATE_WAITING_TEMP;
    return true;
}

static bool read_sht2x_value(sht_t *sensor, uint16_t *raw)
{
    uint8_t data[3];
    if (!sensor->read(sensor->bus_context, sensor->address,
                      data, (uint8_t)sizeof(data)) ||
        !crc8_valid(data, 2u, data[2])) {
        return false;
    }
    *raw = (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
    return true;
}

sht_poll_result_t sht_poll(sht_t *sensor, uint32_t now_ms,
                           sht_sample_t *sample)
{
    if (sensor == NULL || !sensor->initialized || sample == NULL ||
        sensor->state == SHT_STATE_IDLE) {
        return SHT_POLL_ERROR;
    }
    if ((int32_t)(now_ms - sensor->ready_at_ms) < 0) {
        return SHT_POLL_PENDING;
    }

    if (is_sht2x(sensor->model)) {
        if (sensor->state == SHT_STATE_WAITING_TEMP) {
            uint16_t temperature_raw;
            if (!read_sht2x_value(sensor, &temperature_raw)) {
                sensor->state = SHT_STATE_IDLE;
                return SHT_POLL_ERROR;
            }
            sample->temperature_centi_c =
                raw_temperature_centi(temperature_raw);

            const uint8_t humidity_command = 0xf5u;
            if (!sensor->write(sensor->bus_context, sensor->address,
                               &humidity_command, 1u)) {
                sensor->state = SHT_STATE_IDLE;
                return SHT_POLL_ERROR;
            }
            sensor->ready_at_ms = now_ms + 29u;
            sensor->state = SHT_STATE_WAITING_HUMIDITY;
            return SHT_POLL_PENDING;
        }

        uint16_t humidity_raw;
        if (!read_sht2x_value(sensor, &humidity_raw)) {
            sensor->state = SHT_STATE_IDLE;
            return SHT_POLL_ERROR;
        }
        sample->humidity_percent_x100 =
            raw_humidity_percent_x100(humidity_raw);
        sensor->state = SHT_STATE_IDLE;
        return SHT_POLL_READY;
    }

    uint8_t data[6];
    if (!sensor->read(sensor->bus_context, sensor->address,
                      data, (uint8_t)sizeof(data)) ||
        !crc8_valid(data, 2u, data[2]) ||
        !crc8_valid(&data[3], 2u, data[5])) {
        sensor->state = SHT_STATE_IDLE;
        return SHT_POLL_ERROR;
    }

    const uint16_t temperature_raw =
        (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
    const uint16_t humidity_raw =
        (uint16_t)(((uint16_t)data[3] << 8) | data[4]);
    *sample = (sht_sample_t) {
        .temperature_centi_c = raw_temperature_centi(temperature_raw),
        .humidity_percent_x100 = raw_humidity_percent_x100(humidity_raw)
    };
    sensor->state = SHT_STATE_IDLE;
    return SHT_POLL_READY;
}

#endif
