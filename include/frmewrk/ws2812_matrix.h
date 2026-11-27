#ifndef FRMEWRK_WS2812_MATRIX_H
#define FRMEWRK_WS2812_MATRIX_H

#include "frmewrk/ws2812.h"

#ifdef __WS2812_MATRIX__

#define WS2812_MATRIX_WIDTH 8u
#define WS2812_MATRIX_HEIGHT 8u
#define WS2812_MATRIX_LED_COUNT \
    (WS2812_MATRIX_WIDTH * WS2812_MATRIX_HEIGHT)

typedef struct {
    ws2812_t strip;
    uint32_t pixels[WS2812_MATRIX_LED_COUNT];
    bool serpentine;
} ws2812_matrix_t;

bool ws2812_matrix_init(ws2812_matrix_t *matrix, PIO pio,
                        uint state_machine, uint32_t gpio_pin,
                        bool serpentine);
void ws2812_matrix_deinit(ws2812_matrix_t *matrix);
bool ws2812_matrix_set_pixel(ws2812_matrix_t *matrix, uint8_t x, uint8_t y,
                             uint8_t red, uint8_t green, uint8_t blue);
bool ws2812_matrix_show(ws2812_matrix_t *matrix);
bool ws2812_matrix_clear(ws2812_matrix_t *matrix);

#endif

#endif
