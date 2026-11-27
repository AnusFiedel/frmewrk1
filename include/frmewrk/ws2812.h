#ifndef FRMEWRK_WS2812_H
#define FRMEWRK_WS2812_H

#include "frmewrk/config.h"

#if defined(__WS2812__) || defined(__WS2812_PIO__) || \
    defined(__WS2812_RING__) || defined(__WS2812_MATRIX__)

#include "hardware/pio.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    PIO pio;
    uint32_t *pixels;
    size_t pixel_count;
    uint8_t state_machine;
    uint8_t gpio_pin;
    uint8_t program_offset;
    bool initialized;
} ws2812_t;

bool ws2812_init(ws2812_t *strip, PIO pio, uint state_machine,
                 uint32_t gpio_pin, uint32_t *pixel_buffer,
                 size_t pixel_count);
void ws2812_deinit(ws2812_t *strip);
bool ws2812_set_pixel(ws2812_t *strip, size_t index,
                      uint8_t red, uint8_t green, uint8_t blue);
bool ws2812_show(ws2812_t *strip);
bool ws2812_clear(ws2812_t *strip);

#endif

#endif
