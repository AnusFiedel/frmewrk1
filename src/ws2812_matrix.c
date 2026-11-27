#include "frmewrk/ws2812_matrix.h"

#ifdef __WS2812_MATRIX__

bool ws2812_matrix_init(ws2812_matrix_t *matrix, PIO pio,
                        uint state_machine, uint32_t gpio_pin,
                        bool serpentine)
{
    if (matrix == NULL ||
        !ws2812_init(&matrix->strip, pio, state_machine, gpio_pin,
                     matrix->pixels, WS2812_MATRIX_LED_COUNT)) {
        return false;
    }

    matrix->serpentine = serpentine;
    return true;
}

void ws2812_matrix_deinit(ws2812_matrix_t *matrix)
{
    if (matrix != NULL) {
        ws2812_deinit(&matrix->strip);
    }
}

bool ws2812_matrix_set_pixel(ws2812_matrix_t *matrix, uint8_t x, uint8_t y,
                             uint8_t red, uint8_t green, uint8_t blue)
{
    if (matrix == NULL || x >= WS2812_MATRIX_WIDTH ||
        y >= WS2812_MATRIX_HEIGHT) {
        return false;
    }

    const uint8_t column = matrix->serpentine && (y & 1u) != 0u
        ? (uint8_t)(WS2812_MATRIX_WIDTH - 1u - x) : x;
    const size_t index = (size_t)y * WS2812_MATRIX_WIDTH + column;
    return ws2812_set_pixel(&matrix->strip, index, red, green, blue);
}

bool ws2812_matrix_show(ws2812_matrix_t *matrix)
{
    return matrix != NULL && ws2812_show(&matrix->strip);
}

bool ws2812_matrix_clear(ws2812_matrix_t *matrix)
{
    return matrix != NULL && ws2812_clear(&matrix->strip);
}

#endif
