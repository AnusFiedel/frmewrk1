#include "frmewrk/dht.h"

#if defined(__PICO__) && (defined(__DHT11__) || defined(__DHT22__))

#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "FreeRTOS.h"
#include "task.h"
#include "pico/stdlib.h"

#include <stddef.h>

#define DHT_MIN_INTERVAL_MS 2000u
#define DHT_EDGE_TIMEOUT_US 100u
#define DHT_ONE_PULSE_THRESHOLD_US 50u

static bool model_supported(dht_model_t model)
{
    switch (model) {
#ifdef __DHT11__
    case DHT_MODEL_11:
        return true;
#endif
#ifdef __DHT22__
    case DHT_MODEL_22:
        return true;
#endif
    default:
        return false;
    }
}

bool dht_init(dht_t *sensor, uint32_t gpio_pin, dht_model_t model)
{
    if (sensor == NULL || gpio_pin >= NUM_BANK0_GPIOS ||
        !model_supported(model)) {
        return false;
    }

    gpio_init(gpio_pin);
    gpio_pull_up(gpio_pin);
    gpio_set_dir(gpio_pin, GPIO_IN);
    *sensor = (dht_t) {
        .gpio_pin = gpio_pin,
        .model = model
    };
    return true;
}

static bool wait_for_level(uint32_t pin, bool level, uint32_t timeout_us)
{
    const uint32_t start = time_us_32();
    while ((gpio_get(pin) != 0) != level) {
        if ((uint32_t)(time_us_32() - start) >= timeout_us) {
            return false;
        }
        tight_loop_contents();
    }
    return true;
}

static bool capture_frame(uint32_t pin, uint8_t bytes[5])
{
    bool success = wait_for_level(pin, false, DHT_EDGE_TIMEOUT_US) &&
        wait_for_level(pin, true, DHT_EDGE_TIMEOUT_US) &&
        wait_for_level(pin, false, DHT_EDGE_TIMEOUT_US);

    for (uint8_t bit = 0u; success && bit < 40u; ++bit) {
        const uint32_t interrupt_state = save_and_disable_interrupts();
        success = wait_for_level(pin, true, DHT_EDGE_TIMEOUT_US);
        const uint32_t pulse_start = time_us_32();
        if (success) {
            success = wait_for_level(pin, false, DHT_EDGE_TIMEOUT_US);
        }
        if (success) {
            const uint32_t pulse_width = time_us_32() - pulse_start;
            bytes[bit / 8u] <<= 1;
            if (pulse_width > DHT_ONE_PULSE_THRESHOLD_US) {
                bytes[bit / 8u] |= 1u;
            }
        }
        restore_interrupts(interrupt_state);
    }

    return success;
}

bool dht_read(dht_t *sensor, dht_sample_t *sample)
{
    uint8_t bytes[5] = {0u};
    if (sensor == NULL || sample == NULL) {
        return false;
    }

    const uint32_t now_ms = time_us_32() / 1000u;
    if (sensor->has_read &&
        (uint32_t)(now_ms - sensor->last_read_ms) < DHT_MIN_INTERVAL_MS) {
        return false;
    }
    sensor->has_read = true;
    sensor->last_read_ms = now_ms;

    gpio_set_dir(sensor->gpio_pin, GPIO_OUT);
    gpio_put(sensor->gpio_pin, false);
    vTaskDelay(pdMS_TO_TICKS(sensor->model == DHT_MODEL_11 ? 20u : 2u));
    gpio_set_dir(sensor->gpio_pin, GPIO_IN);
    busy_wait_us_32(30u);

    return capture_frame(sensor->gpio_pin, bytes) &&
        dht_decode_frame(sensor->model, bytes, sample);
}

#endif
