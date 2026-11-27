#include "frmewrk/ws2812_ring.h"

#ifdef __WS2812_RING__

bool ws2812_ring_init(ws2812_ring_t *ring, PIO pio, uint state_machine,
                      uint32_t gpio_pin)
{
    if (ring == NULL) {
        return false;
    }

    return ws2812_init(&ring->strip, pio, state_machine, gpio_pin,
                       ring->pixels, WS2812_RING_LED_COUNT);
}

void ws2812_ring_deinit(ws2812_ring_t *ring)
{
    if (ring != NULL) {
        ws2812_deinit(&ring->strip);
    }
}

bool ws2812_ring_set_pixel(ws2812_ring_t *ring, size_t index,
                           uint8_t red, uint8_t green, uint8_t blue)
{
    return ring != NULL &&
        ws2812_set_pixel(&ring->strip, index, red, green, blue);
}

bool ws2812_ring_show(ws2812_ring_t *ring)
{
    return ring != NULL && ws2812_show(&ring->strip);
}

bool ws2812_ring_clear(ws2812_ring_t *ring)
{
    return ring != NULL && ws2812_clear(&ring->strip);
}

#endif
