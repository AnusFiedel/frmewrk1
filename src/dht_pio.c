#include "frmewrk/dht_pio.h"

#ifdef __DHTXX_PIO__

#include "FreeRTOS.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "dhtxx_pio.pio.h"
#include "pico/stdlib.h"
#include "task.h"

#define DHT_PIO_MIN_READ_INTERVAL_MS 2000u

static bool model_supported(dht_model_t model)
{
    switch (model) {
    case DHT_MODEL_11:
#if defined(__DHT11__) || defined(__DHTXX_PIO__)
        return true;
#else
        return false;
#endif
    case DHT_MODEL_22:
#if defined(__DHT22__) || defined(__DHTXX_PIO__)
        return true;
#else
        return false;
#endif
    default:
        return false;
    }
}

bool dht_pio_init(dht_pio_t *sensor, PIO pio, uint8_t state_machine,
                  uint8_t gpio_pin, dht_model_t model,
                  uint32_t timeout_us)
{
    if (sensor == NULL || (pio != pio0 && pio != pio1) ||
        state_machine >= NUM_PIO_STATE_MACHINES ||
        gpio_pin >= NUM_BANK0_GPIOS || !model_supported(model) ||
        timeout_us < 5000u || timeout_us > 20000u ||
        pio_sm_is_claimed(pio, state_machine) ||
        !pio_can_add_program(pio, &dhtxx_pio_program)) {
        return false;
    }

    const uint offset = pio_add_program(pio, &dhtxx_pio_program);
    pio_claim_sm(pio, state_machine);
    pio_gpio_init(pio, gpio_pin);

    pio_sm_config config = dhtxx_pio_program_get_default_config(offset);
    sm_config_set_in_pins(&config, gpio_pin);
    sm_config_set_in_shift(&config, false, true, 32u);
    sm_config_set_clkdiv(
        &config, (float)clock_get_hz(clk_sys) / 1000000.0f);

    pio_sm_init(pio, state_machine, offset, &config);
    pio_sm_set_consecutive_pindirs(pio, state_machine, gpio_pin, 1u, false);
    pio_sm_clear_fifos(pio, state_machine);
    pio_sm_set_enabled(pio, state_machine, true);

    *sensor = (dht_pio_t) {
        .pio = pio,
        .offset = offset,
        .timeout_us = timeout_us,
        .state_machine = state_machine,
        .gpio_pin = gpio_pin,
        .model = model,
        .initialized = true
    };
    return true;
}

bool dht_pio_init_default(dht_pio_t *sensor, dht_model_t model)
{
    PIO pio = APP_DHTXX_PIO_INDEX == 0u ? pio0 : pio1;
    return dht_pio_init(sensor, pio, APP_DHTXX_PIO_STATE_MACHINE,
                        APP_DHTXX_PIO_GPIO, model,
                        APP_DHTXX_PIO_TIMEOUT_US);
}

void dht_pio_deinit(dht_pio_t *sensor)
{
    if (sensor == NULL || !sensor->initialized) {
        return;
    }

    pio_sm_set_enabled(sensor->pio, sensor->state_machine, false);
    pio_sm_clear_fifos(sensor->pio, sensor->state_machine);
    pio_remove_program(sensor->pio, &dhtxx_pio_program, sensor->offset);
    pio_sm_unclaim(sensor->pio, sensor->state_machine);
    sensor->initialized = false;
}

static void reset_capture_state(dht_pio_t *sensor)
{
    pio_sm_set_enabled(sensor->pio, sensor->state_machine, false);
    pio_sm_clear_fifos(sensor->pio, sensor->state_machine);
    pio_sm_restart(sensor->pio, sensor->state_machine);
    pio_sm_exec(sensor->pio, sensor->state_machine,
                pio_encode_jmp(sensor->offset));
    pio_sm_set_enabled(sensor->pio, sensor->state_machine, true);
}

static bool capture_words(dht_pio_t *sensor, uint32_t words[2])
{
    uint8_t word_count = 0u;
    const uint32_t start_us = time_us_32();
    while (word_count < 2u) {
        while (word_count < 2u &&
               !pio_sm_is_rx_fifo_empty(sensor->pio, sensor->state_machine)) {
            words[word_count++] =
                pio_sm_get(sensor->pio, sensor->state_machine);
        }
        if (word_count == 2u) {
            return true;
        }
        if ((uint32_t)(time_us_32() - start_us) >= sensor->timeout_us) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(1u));
    }
    return true;
}

bool dht_pio_read(dht_pio_t *sensor, dht_sample_t *sample)
{
    if (sensor == NULL || !sensor->initialized || sample == NULL) {
        return false;
    }

    const uint32_t now_ms = time_us_32() / 1000u;
    if (sensor->has_read &&
        (uint32_t)(now_ms - sensor->last_read_ms) <
            DHT_PIO_MIN_READ_INTERVAL_MS) {
        return false;
    }
    sensor->has_read = true;
    sensor->last_read_ms = now_ms;

    reset_capture_state(sensor);
    gpio_set_function(sensor->gpio_pin, GPIO_FUNC_SIO);
    gpio_set_dir(sensor->gpio_pin, GPIO_OUT);
    gpio_put(sensor->gpio_pin, false);
    vTaskDelay(pdMS_TO_TICKS(sensor->model == DHT_MODEL_11 ? 20u : 2u));
    gpio_set_dir(sensor->gpio_pin, GPIO_IN);
    gpio_pull_up(sensor->gpio_pin);
    busy_wait_us_32(30u);
    pio_gpio_init(sensor->pio, sensor->gpio_pin);

    pio_sm_put_blocking(sensor->pio, sensor->state_machine, 0u);
    uint32_t words[2];
    if (!capture_words(sensor, words)) {
        reset_capture_state(sensor);
        return false;
    }

    const uint8_t frame[5] = {
        (uint8_t)(words[0] >> 24),
        (uint8_t)(words[0] >> 16),
        (uint8_t)(words[0] >> 8),
        (uint8_t)words[0],
        (uint8_t)words[1]
    };
    return dht_decode_frame(sensor->model, frame, sample);
}

#endif
