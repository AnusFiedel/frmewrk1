#ifndef FRMEWRK_MAX318XX_H
#define FRMEWRK_MAX318XX_H

#include "frmewrk/config.h"

#if defined(__MAX31865__) || defined(__MAX31855__) || defined(__MAX6675__)

#include "hardware/spi.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_MAX318XX_SPI_INDEX
#define APP_MAX318XX_SPI_INDEX 0u
#endif
#ifndef APP_MAX318XX_MISO_PIN
#define APP_MAX318XX_MISO_PIN 16u
#endif
#ifndef APP_MAX318XX_SCK_PIN
#define APP_MAX318XX_SCK_PIN 18u
#endif
#ifndef APP_MAX318XX_MOSI_PIN
#define APP_MAX318XX_MOSI_PIN 19u
#endif
#ifndef APP_MAX318XX_CS_PIN
#define APP_MAX318XX_CS_PIN 17u
#endif
#ifndef APP_MAX318XX_SPI_BAUD_RATE
#define APP_MAX318XX_SPI_BAUD_RATE 1000000u
#endif

#if APP_MAX318XX_SPI_INDEX > 1u
#error "APP_MAX318XX_SPI_INDEX must be 0 or 1"
#endif

typedef enum {
    MAX318XX_MODEL_MAX31865 = 0,
    MAX318XX_MODEL_MAX31855,
    MAX318XX_MODEL_MAX6675
} max318xx_model_t;

typedef struct {
    max318xx_model_t model;
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint32_t spi_baud_rate;
    float rtd_nominal_ohms;
    float rtd_reference_ohms;
    bool three_wire;
    bool fifty_hz;
} max318xx_config_t;

typedef struct {
    int32_t temperature_centi_c;
    int32_t cold_junction_centi_c;
    uint32_t rtd_resistance_milliohms;
    uint8_t fault_status;
    bool cold_junction_available;
    bool valid;
} max318xx_sample_t;

typedef struct {
    max318xx_config_t config;
    uint32_t conversion_ready_us;
    uint8_t rtd_configuration;
    bool initialized;
} max318xx_t;

bool max318xx_init(max318xx_t *sensor, const max318xx_config_t *config);
bool max318xx_init_default(max318xx_t *sensor, max318xx_model_t model,
                           uint8_t chip_select_pin);
bool max318xx_read_sample(max318xx_t *sensor, max318xx_sample_t *sample);

#endif

#endif
