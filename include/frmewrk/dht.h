#ifndef FRMEWRK_DHT_H
#define FRMEWRK_DHT_H

#include "frmewrk/config.h"

#if defined(__DHT11__) || defined(__DHT22__) || defined(__DHTXX_PIO__)

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    DHT_MODEL_11,
    DHT_MODEL_22
} dht_model_t;

typedef struct {
    int16_t temperature_centi_c;
    uint16_t humidity_centi_percent;
} dht_sample_t;

#if defined(__DHT11__) || defined(__DHT22__)
typedef struct {
    uint32_t gpio_pin;
    uint32_t last_read_ms;
    dht_model_t model;
    bool has_read;
} dht_t;

bool dht_init(dht_t *sensor, uint32_t gpio_pin, dht_model_t model);
bool dht_read(dht_t *sensor, dht_sample_t *sample);
#endif

bool dht_decode_frame(dht_model_t model, const uint8_t bytes[5],
                      dht_sample_t *sample);

#endif

#endif
