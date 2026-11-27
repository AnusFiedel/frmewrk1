#include "frmewrk/relay.h"

#if defined(__PICO__) && defined(__RELAY__)

#include "hardware/gpio.h"

static void write_output(relay_t *relay, bool on)
{
    gpio_put(relay->gpio_pin, on == relay->active_high);
    relay->is_on = on;
}

bool relay_init(relay_t *relay, uint32_t gpio_pin, bool active_high)
{
    if (relay == NULL || gpio_pin >= NUM_BANK0_GPIOS) {
        return false;
    }

    *relay = (relay_t) {
        .gpio_pin = (uint8_t)gpio_pin,
        .active_high = active_high,
        .mode = RELAY_MODE_OFF,
        .initialized = true
    };
    gpio_init(gpio_pin);
    gpio_put(gpio_pin, !active_high);
    gpio_set_dir(gpio_pin, GPIO_OUT);
    return true;
}

bool relay_set(relay_t *relay, bool on)
{
    if (relay == NULL || !relay->initialized) {
        return false;
    }

    write_output(relay, on);
    relay->mode = on ? RELAY_MODE_ON : RELAY_MODE_OFF;
    return true;
}

bool relay_pulse(relay_t *relay, uint32_t duration_ms, uint32_t now_ms)
{
    if (relay == NULL || !relay->initialized ||
        duration_ms < RELAY_MIN_DURATION_MS ||
        duration_ms > RELAY_MAX_DURATION_MS) {
        return false;
    }

    write_output(relay, true);
    relay->deadline_ms = now_ms + duration_ms;
    relay->mode = RELAY_MODE_PULSE;
    return true;
}

bool relay_schedule(relay_t *relay, bool target_on, uint32_t delay_ms,
                    uint32_t now_ms)
{
    if (relay == NULL || !relay->initialized ||
        delay_ms < RELAY_MIN_DURATION_MS ||
        delay_ms > RELAY_MAX_DURATION_MS) {
        return false;
    }

    relay->deadline_ms = now_ms + delay_ms;
    relay->timer_target_on = target_on;
    relay->mode = RELAY_MODE_TIMER;
    return true;
}

bool relay_process(relay_t *relay, uint32_t now_ms)
{
    if (relay == NULL || !relay->initialized) {
        return false;
    }
    if ((relay->mode != RELAY_MODE_PULSE &&
         relay->mode != RELAY_MODE_TIMER) ||
        (uint32_t)(now_ms - relay->deadline_ms) >= UINT32_C(0x80000000)) {
        return false;
    }

    const bool target_on = relay->mode == RELAY_MODE_PULSE
        ? false : relay->timer_target_on;
    write_output(relay, target_on);
    relay->mode = target_on ? RELAY_MODE_ON : RELAY_MODE_OFF;
    return true;
}

#endif
