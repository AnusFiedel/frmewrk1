#include "frmewrk/ws2812.h"

#if defined(__PICO__) && \
    (defined(__WS2812__) || defined(__WS2812_PIO__) || \
     defined(__WS2812_RING__) || defined(__WS2812_MATRIX__))

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "ws2812.pio.h"

#include <string.h>

#define WS2812_BIT_RATE_HZ 800000u
#define WS2812_PIO_CYCLES_PER_BIT 10u
#define WS2812_PIXEL_TIME_US 30u
#define WS2812_RESET_TIME_US 300u

bool ws2812_init(ws2812_t *strip, PIO pio, uint state_machine,
                 uint32_t gpio_pin, uint32_t *pixel_buffer,
                 size_t pixel_count)
{
    if (strip == NULL || pixel_buffer == NULL || pixel_count == 0u ||
        (pio != pio0 && pio != pio1) ||
        state_machine >= NUM_PIO_STATE_MACHINES ||
        gpio_pin >= NUM_BANK0_GPIOS ||
        pio_sm_is_claimed(pio, state_machine) ||
        !pio_can_add_program(pio, &ws2812_program)) {
        return false;
    }

    pio_sm_claim(pio, state_machine);
    const uint program_offset = pio_add_program(pio, &ws2812_program);
    pio_sm_clear_fifos(pio, state_machine);
    pio_sm_restart(pio, state_machine);
    pio_gpio_init(pio, gpio_pin);

    pio_sm_config config = ws2812_program_get_default_config(program_offset);
    sm_config_set_sideset_pins(&config, gpio_pin);
    sm_config_set_out_pins(&config, gpio_pin, 1u);
    sm_config_set_out_shift(&config, false, true, 24u);
    sm_config_set_fifo_join(&config, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(
        &config,
        (float)clock_get_hz(clk_sys) /
            ((float)WS2812_BIT_RATE_HZ * WS2812_PIO_CYCLES_PER_BIT));
    pio_sm_set_consecutive_pindirs(pio, state_machine, gpio_pin, 1u, true);
    pio_sm_init(pio, state_machine, program_offset, &config);
    pio_sm_set_enabled(pio, state_machine, true);

    memset(pixel_buffer, 0, pixel_count * sizeof(*pixel_buffer));
    *strip = (ws2812_t) {
        .pio = pio,
        .pixels = pixel_buffer,
        .pixel_count = pixel_count,
        .state_machine = (uint8_t)state_machine,
        .gpio_pin = (uint8_t)gpio_pin,
        .program_offset = (uint8_t)program_offset,
        .initialized = true
    };
    return true;
}

void ws2812_deinit(ws2812_t *strip)
{
    if (strip == NULL || !strip->initialized) {
        return;
    }

    pio_sm_set_enabled(strip->pio, strip->state_machine, false);
    pio_sm_unclaim(strip->pio, strip->state_machine);
    pio_remove_program(strip->pio, &ws2812_program, strip->program_offset);
    *strip = (ws2812_t) {0};
}

bool ws2812_set_pixel(ws2812_t *strip, size_t index,
                      uint8_t red, uint8_t green, uint8_t blue)
{
    if (strip == NULL || !strip->initialized || index >= strip->pixel_count) {
        return false;
    }

    strip->pixels[index] = ((uint32_t)green << 16u) |
        ((uint32_t)red << 8u) | blue;
    return true;
}

bool ws2812_show(ws2812_t *strip)
{
    if (strip == NULL || !strip->initialized) {
        return false;
    }

    for (size_t index = 0u; index < strip->pixel_count; ++index) {
        pio_sm_put_blocking(strip->pio, strip->state_machine,
                            strip->pixels[index] << 8u);
    }
    while (!pio_sm_is_tx_fifo_empty(strip->pio, strip->state_machine)) {
        tight_loop_contents();
    }
    busy_wait_us_32(WS2812_PIXEL_TIME_US + WS2812_RESET_TIME_US);
    return true;
}

bool ws2812_clear(ws2812_t *strip)
{
    if (strip == NULL || !strip->initialized) {
        return false;
    }

    memset(strip->pixels, 0, strip->pixel_count * sizeof(*strip->pixels));
    return ws2812_show(strip);
}

#endif
