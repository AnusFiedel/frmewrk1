#include "frmewrk/max318xx.h"

#if defined(__MAX31865__) || defined(__MAX31855__) || defined(__MAX6675__)

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <stddef.h>

#define MAX31865_REG_CONFIG 0x00u
#define MAX31865_REG_RTD_MSB 0x01u
#define MAX31865_REG_FAULT_STATUS 0x07u
#define MAX31865_CONFIG_BIAS 0x80u
#define MAX31865_CONFIG_AUTO_CONVERT 0x40u
#define MAX31865_CONFIG_3WIRE 0x10u
#define MAX31865_CONFIG_FAULT_CLEAR 0x02u
#define MAX31865_CONFIG_50HZ 0x01u
#define MAX31865_CONVERSION_TIME_US 100000u

static bool supported_model(max318xx_model_t model)
{
    switch (model) {
    case MAX318XX_MODEL_MAX31865:
#ifdef __MAX31865__
        return true;
#else
        return false;
#endif
    case MAX318XX_MODEL_MAX31855:
#ifdef __MAX31855__
        return true;
#else
        return false;
#endif
    case MAX318XX_MODEL_MAX6675:
#ifdef __MAX6675__
        return true;
#else
        return false;
#endif
    default:
        return false;
    }
}

static bool spi_pins_valid(spi_inst_t *spi, uint8_t miso_pin,
                           uint8_t sck_pin, uint8_t mosi_pin)
{
    static const uint8_t spi0_miso[] = {0u, 4u, 16u, 20u};
    static const uint8_t spi0_sck[] = {2u, 6u, 18u, 22u};
    static const uint8_t spi0_mosi[] = {3u, 7u, 19u, 23u};
    static const uint8_t spi1_miso[] = {8u, 12u, 24u, 28u};
    static const uint8_t spi1_sck[] = {10u, 14u, 26u};
    static const uint8_t spi1_mosi[] = {11u, 15u, 27u};
    const uint8_t *miso_pins;
    const uint8_t *sck_pins;
    const uint8_t *mosi_pins;
    size_t miso_count;
    size_t sck_count;
    size_t mosi_count;

    if (spi == spi0) {
        miso_pins = spi0_miso;
        sck_pins = spi0_sck;
        mosi_pins = spi0_mosi;
        miso_count = 4u;
        sck_count = 4u;
        mosi_count = 4u;
    } else if (spi == spi1) {
        miso_pins = spi1_miso;
        sck_pins = spi1_sck;
        mosi_pins = spi1_mosi;
        miso_count = 4u;
        sck_count = 3u;
        mosi_count = 3u;
    } else {
        return false;
    }

    bool miso_valid = false;
    bool sck_valid = false;
    bool mosi_valid = false;
    for (size_t index = 0u; index < miso_count; ++index) {
        miso_valid = miso_valid || miso_pin == miso_pins[index];
    }
    for (size_t index = 0u; index < sck_count; ++index) {
        sck_valid = sck_valid || sck_pin == sck_pins[index];
    }
    for (size_t index = 0u; index < mosi_count; ++index) {
        mosi_valid = mosi_valid || mosi_pin == mosi_pins[index];
    }
    return miso_valid && sck_valid && mosi_valid &&
        miso_pin != sck_pin && miso_pin != mosi_pin &&
        sck_pin != mosi_pin;
}

static void select_device(max318xx_t *sensor)
{
    const spi_cpha_t cpha =
        sensor->config.model == MAX318XX_MODEL_MAX31865
            ? SPI_CPHA_1 : SPI_CPHA_0;
    (void)spi_set_baudrate(sensor->config.spi,
                           sensor->config.spi_baud_rate);
    spi_set_format(sensor->config.spi, 8u, SPI_CPOL_0, cpha, SPI_MSB_FIRST);
    gpio_put(sensor->config.cs_pin, 0);
}

static void deselect_device(max318xx_t *sensor)
{
    gpio_put(sensor->config.cs_pin, 1);
}

static bool transfer(max318xx_t *sensor, const uint8_t *transmit,
                     uint8_t *receive, size_t length)
{
    select_device(sensor);
    const int transferred = spi_write_read_blocking(
        sensor->config.spi, transmit, receive, length);
    deselect_device(sensor);
    return transferred == (int)length;
}

static bool write_register(max318xx_t *sensor, uint8_t reg, uint8_t value)
{
    const uint8_t transmit[2] = {(uint8_t)(reg | 0x80u), value};
    uint8_t receive[2];
    return transfer(sensor, transmit, receive, sizeof(transmit));
}

static bool read_registers(max318xx_t *sensor, uint8_t reg,
                           uint8_t *data, uint8_t length)
{
    if (data == NULL || length == 0u || length > 2u) {
        return false;
    }
    uint8_t transmit[3] = {reg, 0u, 0u};
    uint8_t receive[3] = {0u};
    if (!transfer(sensor, transmit, receive, (size_t)length + 1u)) {
        return false;
    }
    for (uint8_t index = 0u; index < length; ++index) {
        data[index] = receive[index + 1u];
    }
    return true;
}

bool max318xx_init(max318xx_t *sensor, const max318xx_config_t *config)
{
    if (sensor == NULL || config == NULL ||
        !supported_model(config->model) || config->spi_baud_rate == 0u ||
        config->spi_baud_rate >
            (config->model == MAX318XX_MODEL_MAX6675 ? 4300000u : 5000000u) ||
        !gpio_is_valid(config->cs_pin) ||
        !spi_pins_valid(config->spi, config->miso_pin, config->sck_pin,
                        config->mosi_pin) ||
        config->cs_pin == config->miso_pin ||
        config->cs_pin == config->sck_pin ||
        config->cs_pin == config->mosi_pin ||
        (config->model == MAX318XX_MODEL_MAX31865 &&
         (!(config->rtd_nominal_ohms > 0.0f &&
            config->rtd_nominal_ohms <= 10000.0f) ||
          !(config->rtd_reference_ohms > 0.0f &&
            config->rtd_reference_ohms <= 100000.0f)))) {
        return false;
    }

    *sensor = (max318xx_t) {
        .config = *config
    };
    if (spi_init(config->spi, config->spi_baud_rate) == 0u) {
        return false;
    }
    gpio_set_function(config->miso_pin, GPIO_FUNC_SPI);
    gpio_set_function(config->sck_pin, GPIO_FUNC_SPI);
    gpio_set_function(config->mosi_pin, GPIO_FUNC_SPI);
    gpio_init(config->cs_pin);
    gpio_set_dir(config->cs_pin, GPIO_OUT);
    gpio_put(config->cs_pin, 1);
    sensor->initialized = true;

    if (config->model == MAX318XX_MODEL_MAX31865) {
        sensor->rtd_configuration = MAX31865_CONFIG_BIAS |
            MAX31865_CONFIG_AUTO_CONVERT |
            (config->three_wire ? MAX31865_CONFIG_3WIRE : 0u) |
            (config->fifty_hz ? MAX31865_CONFIG_50HZ : 0u);
        if (!write_register(sensor, MAX31865_REG_CONFIG,
                            (uint8_t)(sensor->rtd_configuration |
                                      MAX31865_CONFIG_FAULT_CLEAR))) {
            sensor->initialized = false;
            return false;
        }
        sensor->conversion_ready_us =
            time_us_32() + MAX31865_CONVERSION_TIME_US;
    }
    return true;
}

bool max318xx_init_default(max318xx_t *sensor, max318xx_model_t model,
                           uint8_t chip_select_pin)
{
    const max318xx_config_t config = {
        .model = model,
        .spi = APP_MAX318XX_SPI_INDEX == 0u ? spi0 : spi1,
        .miso_pin = APP_MAX318XX_MISO_PIN,
        .sck_pin = APP_MAX318XX_SCK_PIN,
        .mosi_pin = APP_MAX318XX_MOSI_PIN,
        .cs_pin = chip_select_pin,
        .spi_baud_rate = APP_MAX318XX_SPI_BAUD_RATE,
        .rtd_nominal_ohms = 100.0f,
        .rtd_reference_ohms = 430.0f
    };
    return max318xx_init(sensor, &config);
}

static int32_t sign_extend(uint32_t value, uint8_t bits)
{
    const uint32_t sign_bit = 1u << (bits - 1u);
    if ((value & sign_bit) == 0u) {
        return (int32_t)value;
    }
    return (int32_t)value - (int32_t)(1u << bits);
}

static int32_t sixteenth_degrees_to_centi(int32_t value)
{
    const int32_t scaled = value * 25;
    return scaled >= 0 ? (scaled + 2) / 4 : (scaled - 2) / 4;
}

static bool rtd_temperature(float resistance, float nominal,
                            int32_t *temperature_centi)
{
    const float a = 0.0039083f;
    const float b = -0.0000005775f;
    const float c = -0.000000000004183f;
    if (resistance <= 0.0f || nominal <= 0.0f || temperature_centi == NULL) {
        return false;
    }

    float temperature = (resistance / nominal - 1.0f) / a;
    for (uint8_t iteration = 0u; iteration < 8u; ++iteration) {
        const float t2 = temperature * temperature;
        const float negative_term = temperature < 0.0f
            ? c * (temperature - 100.0f) * t2 * temperature : 0.0f;
        const float polynomial = 1.0f + a * temperature + b * t2 +
            negative_term;
        const float derivative = a + 2.0f * b * temperature +
            (temperature < 0.0f
                ? c * (4.0f * t2 * temperature -
                       300.0f * t2) : 0.0f);
        if (derivative == 0.0f) {
            return false;
        }
        const float correction =
            (nominal * polynomial - resistance) / (nominal * derivative);
        temperature -= correction;
        if (correction > -0.001f && correction < 0.001f) {
            break;
        }
    }
    if (temperature < -200.0f || temperature > 850.0f) {
        return false;
    }
    const float scaled = temperature * 100.0f;
    *temperature_centi = (int32_t)(scaled +
        (scaled >= 0.0f ? 0.5f : -0.5f));
    return true;
}

static bool read_max31865(max318xx_t *sensor, max318xx_sample_t *sample)
{
    if ((int32_t)(time_us_32() - sensor->conversion_ready_us) < 0) {
        return false;
    }

    uint8_t rtd[2];
    uint8_t fault_status;
    if (!read_registers(sensor, MAX31865_REG_RTD_MSB, rtd, 2u) ||
        !read_registers(sensor, MAX31865_REG_FAULT_STATUS, &fault_status, 1u)) {
        return false;
    }
    sample->fault_status = fault_status;
    const uint16_t raw = (uint16_t)(((uint16_t)rtd[0] << 8) | rtd[1]) >> 1;
    const float resistance =
        ((float)raw / 32768.0f) * sensor->config.rtd_reference_ohms;
    sample->rtd_resistance_milliohms =
        (uint32_t)(resistance * 1000.0f + 0.5f);
    sample->valid = rtd_temperature(
        resistance, sensor->config.rtd_nominal_ohms,
        &sample->temperature_centi_c) && fault_status == 0u;

    if (fault_status != 0u &&
        !write_register(sensor, MAX31865_REG_CONFIG,
                        (uint8_t)(sensor->rtd_configuration |
                                  MAX31865_CONFIG_FAULT_CLEAR))) {
        return false;
    }
    return true;
}

static bool read_max31855(max318xx_t *sensor, max318xx_sample_t *sample)
{
    const uint8_t transmit[4] = {0u, 0u, 0u, 0u};
    uint8_t receive[4];
    if (!transfer(sensor, transmit, receive, sizeof(transmit))) {
        return false;
    }

    const uint32_t word = ((uint32_t)receive[0] << 24) |
        ((uint32_t)receive[1] << 16) |
        ((uint32_t)receive[2] << 8) | receive[3];
    const int32_t thermocouple = sign_extend((word >> 18) & 0x3fffu, 14u);
    const int32_t cold_junction = sign_extend((word >> 4) & 0x0fffu, 12u);
    const bool fault = (word & (1u << 16)) != 0u;
    sample->temperature_centi_c = thermocouple * 25;
    sample->cold_junction_centi_c =
        sixteenth_degrees_to_centi(cold_junction);
    sample->cold_junction_available = true;
    sample->fault_status = fault
        ? (uint8_t)((word & 0x07u) | 0x80u) : 0u;
    sample->valid = !fault &&
        sample->temperature_centi_c >= -27000 &&
        sample->temperature_centi_c <= 180000;
    return true;
}

static bool read_max6675(max318xx_t *sensor, max318xx_sample_t *sample)
{
    const uint8_t transmit[2] = {0u, 0u};
    uint8_t receive[2];
    if (!transfer(sensor, transmit, receive, sizeof(transmit))) {
        return false;
    }

    const uint16_t word =
        (uint16_t)(((uint16_t)receive[0] << 8) | receive[1]);
    sample->temperature_centi_c =
        (int32_t)((word >> 3) & 0x0fffu) * 25;
    sample->fault_status = (word & 0x04u) != 0u
        ? 0x04u : ((word & 0x8000u) != 0u ? 0x80u : 0u);
    sample->valid = sample->fault_status == 0u;
    return true;
}

bool max318xx_read_sample(max318xx_t *sensor, max318xx_sample_t *sample)
{
    if (sensor == NULL || !sensor->initialized || sample == NULL) {
        return false;
    }

    *sample = (max318xx_sample_t) {0};
    switch (sensor->config.model) {
    case MAX318XX_MODEL_MAX31865:
        return read_max31865(sensor, sample);
    case MAX318XX_MODEL_MAX31855:
        return read_max31855(sensor, sample);
    case MAX318XX_MODEL_MAX6675:
        return read_max6675(sensor, sample);
    default:
        return false;
    }
}

#endif
