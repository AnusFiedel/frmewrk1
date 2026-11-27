#include "frmewrk/bmp280.h"

#if defined(__BMP280__) || defined(__BME280__)

#include <stddef.h>

#define BMP280_REG_CALIB_TP 0x88u
#define BMP280_REG_CHIP_ID 0xd0u
#define BMP280_REG_CALIB_H1 0xa1u
#define BMP280_REG_CALIB_H2 0xe1u
#define BMP280_REG_CTRL_HUM 0xf2u
#define BMP280_REG_STATUS 0xf3u
#define BMP280_REG_CTRL_MEAS 0xf4u
#define BMP280_REG_CONFIG 0xf5u
#define BMP280_REG_PRESS_MSB 0xf7u
#define BMP280_ID_BMP280 0x58u
#define BMP280_ID_BME280 0x60u

static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[1] << 8) | data[0];
}

static int16_t read_i16_le(const uint8_t *data)
{
    const uint16_t raw = read_u16_le(data);
    return raw <= INT16_MAX ? (int16_t)raw
                            : (int16_t)((int32_t)raw - 65536);
}

static int16_t sign_extend_12(uint16_t value)
{
    return value < 0x0800u ? (int16_t)value : (int16_t)((int32_t)value - 4096);
}

static bool supported_id(uint8_t chip_id)
{
    if (chip_id == BMP280_ID_BMP280) {
#ifdef __BMP280__
        return true;
#else
        return false;
#endif
    }
    if (chip_id == BMP280_ID_BME280) {
#ifdef __BME280__
        return true;
#else
        return false;
#endif
    }
    return false;
}

static bool read_calibration(bmp280_t *sensor)
{
    uint8_t tp[24];

    if (!sensor->read(sensor->bus_context, sensor->address, BMP280_REG_CALIB_TP,
                      tp, (uint8_t)sizeof(tp))) {
        return false;
    }

    bmp280_calibration_t *cal = &sensor->calibration;
    cal->t1 = read_u16_le(&tp[0]);
    cal->t2 = read_i16_le(&tp[2]);
    cal->t3 = read_i16_le(&tp[4]);
    cal->p1 = read_u16_le(&tp[6]);
    cal->p2 = read_i16_le(&tp[8]);
    cal->p3 = read_i16_le(&tp[10]);
    cal->p4 = read_i16_le(&tp[12]);
    cal->p5 = read_i16_le(&tp[14]);
    cal->p6 = read_i16_le(&tp[16]);
    cal->p7 = read_i16_le(&tp[18]);
    cal->p8 = read_i16_le(&tp[20]);
    cal->p9 = read_i16_le(&tp[22]);

    if (cal->p1 == 0u) {
        return false;
    }

    if (sensor->model == BMP280_MODEL_BME280) {
        uint8_t h1;
        uint8_t humidity[7];
        if (!sensor->read(sensor->bus_context, sensor->address, BMP280_REG_CALIB_H1,
                          &h1, 1u) ||
            !sensor->read(sensor->bus_context, sensor->address, BMP280_REG_CALIB_H2,
                          humidity, (uint8_t)sizeof(humidity))) {
            return false;
        }
        cal->h1 = h1;
        cal->h2 = read_i16_le(&humidity[0]);
        cal->h3 = humidity[2];
        cal->h4 = sign_extend_12((uint16_t)(((uint16_t)humidity[3] << 4) |
                                            (humidity[4] & 0x0fu)));
        cal->h5 = sign_extend_12((uint16_t)(((uint16_t)humidity[5] << 4) |
                                            (humidity[4] >> 4)));
        cal->h6 = humidity[6] < 128u ? (int8_t)humidity[6]
                                     : (int8_t)((int16_t)humidity[6] - 256);
    }
    return true;
}

bool bmp280_init(bmp280_t *sensor, uint8_t address,
                 i2c_register_read_fn read, i2c_register_write_fn write,
                 void *bus_context)
{
    uint8_t chip_id;
    const uint8_t filter_off = 0u;
    const uint8_t oversampling_humidity_x1 = 1u;
    const uint8_t oversampling_temp_pressure_normal = 0x27u;

    if (sensor == NULL || (address != 0x76u && address != 0x77u) ||
        read == NULL || write == NULL) {
        return false;
    }

    if (!read(bus_context, address, BMP280_REG_CHIP_ID, &chip_id, 1u) ||
        !supported_id(chip_id)) {
        return false;
    }

    *sensor = (bmp280_t) {
        .address = address,
        .model = chip_id == BMP280_ID_BME280
            ? BMP280_MODEL_BME280 : BMP280_MODEL_BMP280,
        .read = read,
        .write = write,
        .bus_context = bus_context
    };

    if (!read_calibration(sensor)) {
        return false;
    }

    if (sensor->model == BMP280_MODEL_BME280 &&
        !sensor->write(bus_context, address, BMP280_REG_CTRL_HUM,
                       &oversampling_humidity_x1, 1u)) {
        return false;
    }
    if (!sensor->write(bus_context, address, BMP280_REG_CONFIG, &filter_off, 1u) ||
        !sensor->write(bus_context, address, BMP280_REG_CTRL_MEAS,
                       &oversampling_temp_pressure_normal, 1u)) {
        return false;
    }

    return true;
}

static bool compensate_temperature(bmp280_t *sensor, int32_t adc_temperature,
                                   int32_t *temperature_centi_c)
{
    const bmp280_calibration_t *cal = &sensor->calibration;
    const int64_t var1 =
        ((((int64_t)(adc_temperature >> 3) - ((int64_t)cal->t1 * 2)) *
          cal->t2) >> 11);
    const int64_t delta = (adc_temperature >> 4) - (int64_t)cal->t1;
    const int64_t var2 = (((delta * delta) >> 12) * cal->t3) >> 14;
    const int64_t t_fine = var1 + var2;
    if (t_fine < -1000000 || t_fine > 1000000) {
        return false;
    }

    sensor->t_fine = (int32_t)t_fine;
    const int64_t temperature = ((t_fine * 5) + 128) >> 8;
    if (temperature < INT32_MIN || temperature > INT32_MAX) {
        return false;
    }
    *temperature_centi_c = (int32_t)temperature;
    return true;
}

static bool compensate_pressure(const bmp280_t *sensor, int32_t adc_pressure,
                                uint32_t *pressure_pa)
{
    const bmp280_calibration_t *cal = &sensor->calibration;
    int64_t var1 = (int64_t)sensor->t_fine - 128000;
    int64_t var2 = var1 * var1 * cal->p6;
    var2 += (var1 * cal->p5) * (INT64_C(1) << 17);
    var2 += (int64_t)cal->p4 * (INT64_C(1) << 35);
    var1 = ((var1 * var1 * cal->p3) >> 8) +
        ((var1 * cal->p2) * (INT64_C(1) << 12));
    var1 = (((INT64_C(1) << 47) + var1) * cal->p1) >> 33;
    if (var1 == 0) {
        return false;
    }

    int64_t pressure = 1048576 - adc_pressure;
    pressure = (((pressure * (INT64_C(1) << 31)) - var2) * 3125) / var1;
    var1 = ((int64_t)cal->p9 * (pressure >> 13) * (pressure >> 13)) >> 25;
    var2 = ((int64_t)cal->p8 * pressure) >> 19;
    pressure = ((pressure + var1 + var2) >> 8) + ((int64_t)cal->p7 * 16);
    if (pressure < 0 || pressure > (int64_t)UINT32_MAX * 256) {
        return false;
    }
    *pressure_pa = (uint32_t)(pressure >> 8);
    return true;
}

static uint16_t compensate_humidity(const bmp280_t *sensor, uint16_t adc_humidity)
{
    const bmp280_calibration_t *cal = &sensor->calibration;
    int64_t value = sensor->t_fine - 76800;

    value = (((((int64_t)adc_humidity * (INT64_C(1) << 14)) -
        ((int64_t)cal->h4 * (INT64_C(1) << 20)) -
        ((int64_t)cal->h5 * value)) + 16384) >> 15) *
        (((((((int64_t)value * cal->h6) >> 10) *
        ((((int64_t)value * cal->h3) >> 11) + 32768)) >> 10) + 2097152) *
        cal->h2 + 8192) >> 14);
    value -= (((((value >> 15) * (value >> 15)) >> 7) * cal->h1) >> 4);
    if (value < 0) {
        value = 0;
    } else if (value > 419430400) {
        value = 419430400;
    }

    const uint32_t humidity_q10 = (uint32_t)(value >> 12);
    return (uint16_t)((humidity_q10 * 100u + 512u) / 1024u);
}

bool bmp280_read_sample(bmp280_t *sensor, bmp280_sample_t *sample)
{
    uint8_t status;
    uint8_t raw[8];
    const uint8_t sample_length =
        sensor != NULL && sensor->model == BMP280_MODEL_BME280 ? 8u : 6u;
    if (sensor == NULL || sample == NULL ||
        !sensor->read(sensor->bus_context, sensor->address, BMP280_REG_STATUS,
                      &status, 1u)) {
        return false;
    }
    if ((status & 0x08u) != 0u ||
        !sensor->read(sensor->bus_context, sensor->address, BMP280_REG_PRESS_MSB,
                      raw, sample_length)) {
        return false;
    }

    const int32_t adc_pressure =
        ((int32_t)raw[0] << 12) | ((int32_t)raw[1] << 4) | (raw[2] >> 4);
    const int32_t adc_temperature =
        ((int32_t)raw[3] << 12) | ((int32_t)raw[4] << 4) | (raw[5] >> 4);
    if (adc_pressure == 0x80000 || adc_temperature == 0x80000) {
        return false;
    }

    bmp280_sample_t result = {0};
    if (!compensate_temperature(sensor, adc_temperature,
                                &result.temperature_centi_c) ||
        !compensate_pressure(sensor, adc_pressure, &result.pressure_pa)) {
        return false;
    }
    if (sensor->model == BMP280_MODEL_BME280) {
        const uint16_t adc_humidity =
            (uint16_t)((uint16_t)raw[6] << 8) | raw[7];
        result.humidity_percent_x100 = compensate_humidity(sensor, adc_humidity);
    }

    *sample = result;
    return true;
}

#endif
