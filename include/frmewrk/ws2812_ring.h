#ifndef FRMEWRK_WS2812_RING_H
#define FRMEWRK_WS2812_RING_H

#include "frmewrk/ws2812.h"

#ifdef __WS2812_RING__

#define WS2812_RING_LED_COUNT 12u

typedef struct {
    ws2812_t strip;
    uint32_t pixels[WS2812_RING_LED_COUNT];
} ws2812_ring_t;

bool ws2812_ring_init(ws2812_ring_t *ring, PIO pio, uint state_machine,
                      uint32_t gpio_pin);
void ws2812_ring_deinit(ws2812_ring_t *ring);
bool ws2812_ring_set_pixel(ws2812_ring_t *ring, size_t index,
                           uint8_t red, uint8_t green, uint8_t blue);
bool ws2812_ring_show(ws2812_ring_t *ring);
bool ws2812_ring_clear(ws2812_ring_t *ring);

#endif

#endif
