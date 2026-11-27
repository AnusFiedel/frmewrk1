#ifndef FRMEWRK_DHT_PIO_H
#define FRMEWRK_DHT_PIO_H

#include "frmewrk/config.h"

#ifdef __DHTXX_PIO__

#include "frmewrk/dht.h"

#include "hardware/pio.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_DHTXX_PIO_INDEX
#define APP_DHTXX_PIO_INDEX 1u
#endif
#ifndef APP_DHTXX_PIO_STATE_MACHINE
#define APP_DHTXX_PIO_STATE_MACHINE 1u
#endif
#ifndef APP_DHTXX_PIO_GPIO
#define APP_DHTXX_PIO_GPIO 2u
#endif
#ifndef APP_DHTXX_PIO_TIMEOUT_US
#define APP_DHTXX_PIO_TIMEOUT_US 8000u
#endif

#if APP_DHTXX_PIO_INDEX > 1u
#error "APP_DHTXX_PIO_INDEX must be 0 or 1"
#endif
#if APP_DHTXX_PIO_STATE_MACHINE > 3u
#error "APP_DHTXX_PIO_STATE_MACHINE must be in the range 0-3"
#endif
#if APP_DHTXX_PIO_GPIO > 29u
#error "APP_DHTXX_PIO_GPIO must be in the range 0-29"
#endif

typedef struct {
    PIO pio;
    uint offset;
    uint32_t last_read_ms;
    uint32_t timeout_us;
    uint8_t state_machine;
    uint8_t gpio_pin;
    dht_model_t model;
    bool has_read;
    bool initialized;
} dht_pio_t;

bool dht_pio_init(dht_pio_t *sensor, PIO pio, uint8_t state_machine,
                  uint8_t gpio_pin, dht_model_t model,
                  uint32_t timeout_us);
bool dht_pio_init_default(dht_pio_t *sensor, dht_model_t model);
void dht_pio_deinit(dht_pio_t *sensor);
bool dht_pio_read(dht_pio_t *sensor, dht_sample_t *sample);

#endif

#endif
