#ifndef FRMEWRK_RELAY_H
#define FRMEWRK_RELAY_H

#include "frmewrk/config.h"

#ifdef __RELAY__

#include <stdbool.h>
#include <stdint.h>

#define RELAY_MIN_DURATION_MS 100u
#define RELAY_MAX_DURATION_MS 300000u

typedef enum {
    RELAY_MODE_OFF = 0,
    RELAY_MODE_ON,
    RELAY_MODE_PULSE,
    RELAY_MODE_TIMER
} relay_mode_t;

typedef struct {
    uint32_t deadline_ms;
    uint8_t gpio_pin;
    relay_mode_t mode;
    bool active_high;
    bool is_on;
    bool timer_target_on;
    bool initialized;
} relay_t;

bool relay_init(relay_t *relay, uint32_t gpio_pin, bool active_high);
bool relay_set(relay_t *relay, bool on);
bool relay_pulse(relay_t *relay, uint32_t duration_ms, uint32_t now_ms);
bool relay_schedule(relay_t *relay, bool target_on, uint32_t delay_ms,
                    uint32_t now_ms);
bool relay_process(relay_t *relay, uint32_t now_ms);

#endif

#endif
