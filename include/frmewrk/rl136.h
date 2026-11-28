#ifndef FRMEWRK_RL136_H
#define FRMEWRK_RL136_H

#include "frmewrk/config.h"

#ifdef __RL136__

#include <stdbool.h>
#include <stdint.h>

typedef bool (*rl136_pin_read_fn)(void *context);

typedef struct {
    rl136_pin_read_fn read;
    void *context;
    bool active_low;
    bool initialized;
} rl136_t;

bool rl136_init(rl136_t *sensor, rl136_pin_read_fn read, void *context,
                bool active_low);
bool rl136_read_level(rl136_t *sensor, bool *flood_detected);

#ifdef __PICO__
bool rl136_init_gpio(rl136_t *sensor, uint8_t gpio_pin, bool active_low);
#endif

#endif

#endif
