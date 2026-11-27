#include "frmewrk/birelay.h"

#if defined(__PICO__) && defined(__BIRELAY__)

#include "hardware/gpio.h"

static void write_coils(birelay_t *relay, bool set, bool reset)
{
    const bool inactive_level = !relay->active_high;
    gpio_put(relay->set_gpio, inactive_level);
    gpio_put(relay->reset_gpio, inactive_level);
    if (set) {
        gpio_put(relay->set_gpio, relay->active_high);
    } else if (reset) {
        gpio_put(relay->reset_gpio, relay->active_high);
    }
}

static bool deadline_reached(uint32_t now_ms, uint32_t deadline_ms)
{
    return (uint32_t)(now_ms - deadline_ms) < UINT32_C(0x80000000);
}

static void begin_coil_pulse(birelay_t *relay, bool target_on,
                             uint32_t now_ms)
{
    relay->pending_target_on = target_on;
    relay->deadline_ms = now_ms + relay->coil_pulse_ms;
    relay->mode = BIRELAY_MODE_COIL_PULSE;
    write_coils(relay, target_on, !target_on);
}

bool birelay_init(birelay_t *relay, uint32_t set_gpio, uint32_t reset_gpio,
                  bool active_high, bool initial_on,
                  uint32_t coil_pulse_ms)
{
    if (relay == NULL || set_gpio >= NUM_BANK0_GPIOS ||
        reset_gpio >= NUM_BANK0_GPIOS || set_gpio == reset_gpio ||
        coil_pulse_ms < BIRELAY_MIN_COIL_MS ||
        coil_pulse_ms > BIRELAY_MAX_COIL_MS) {
        return false;
    }

    *relay = (birelay_t) {
        .coil_pulse_ms = coil_pulse_ms,
        .set_gpio = (uint8_t)set_gpio,
        .reset_gpio = (uint8_t)reset_gpio,
        .active_high = active_high,
        .is_on = initial_on,
        .mode = BIRELAY_MODE_IDLE,
        .initialized = true
    };

    gpio_init(set_gpio);
    gpio_put(set_gpio, !active_high);
    gpio_set_dir(set_gpio, GPIO_OUT);
    gpio_init(reset_gpio);
    gpio_put(reset_gpio, !active_high);
    gpio_set_dir(reset_gpio, GPIO_OUT);
    return true;
}

void birelay_deinit(birelay_t *relay)
{
    if (relay == NULL || !relay->initialized) {
        return;
    }

    write_coils(relay, false, false);
    relay->initialized = false;
    relay->mode = BIRELAY_MODE_IDLE;
}

bool birelay_set(birelay_t *relay, bool on, uint32_t now_ms)
{
    if (relay == NULL || !relay->initialized) {
        return false;
    }
    relay->pulse_duration_ms = 0u;

    if (relay->mode == BIRELAY_MODE_COIL_PULSE) {
        if (relay->pending_target_on == on) {
            return true;
        }
        begin_coil_pulse(relay, on, now_ms);
        return true;
    }
    if (relay->mode == BIRELAY_MODE_PULSE_RESET && on) {
        begin_coil_pulse(relay, true, now_ms);
        return true;
    }

    if (relay->is_on == on) {
        write_coils(relay, false, false);
        relay->mode = BIRELAY_MODE_IDLE;
        return true;
    }

    begin_coil_pulse(relay, on, now_ms);
    return true;
}

bool birelay_pulse(birelay_t *relay, uint32_t duration_ms, uint32_t now_ms)
{
    if (relay == NULL || !relay->initialized ||
        duration_ms < BIRELAY_MIN_PULSE_MS ||
        duration_ms > BIRELAY_MAX_PULSE_MS) {
        return false;
    }

    relay->pulse_duration_ms = duration_ms;
    if (relay->is_on) {
        write_coils(relay, false, false);
        relay->deadline_ms = now_ms + duration_ms;
        relay->mode = BIRELAY_MODE_PULSE_HOLD;
    } else {
        begin_coil_pulse(relay, true, now_ms);
    }
    return true;
}

bool birelay_schedule(birelay_t *relay, bool target_on, uint32_t delay_ms,
                      uint32_t now_ms)
{
    if (relay == NULL || !relay->initialized ||
        delay_ms < BIRELAY_MIN_PULSE_MS ||
        delay_ms > BIRELAY_MAX_PULSE_MS ||
        relay->mode == BIRELAY_MODE_COIL_PULSE ||
        relay->mode == BIRELAY_MODE_PULSE_RESET) {
        return false;
    }

    write_coils(relay, false, false);
    relay->pulse_duration_ms = 0u;
    relay->pending_target_on = target_on;
    relay->deadline_ms = now_ms + delay_ms;
    relay->mode = BIRELAY_MODE_TIMER;
    return true;
}

bool birelay_process(birelay_t *relay, uint32_t now_ms)
{
    if (relay == NULL || !relay->initialized) {
        return false;
    }
    if (relay->mode == BIRELAY_MODE_IDLE ||
        !deadline_reached(now_ms, relay->deadline_ms)) {
        return false;
    }

    switch (relay->mode) {
    case BIRELAY_MODE_TIMER:
        if (relay->pending_target_on != relay->is_on) {
            begin_coil_pulse(relay, relay->pending_target_on, now_ms);
        } else {
            relay->mode = BIRELAY_MODE_IDLE;
        }
        break;
    case BIRELAY_MODE_COIL_PULSE:
        write_coils(relay, false, false);
        relay->is_on = relay->pending_target_on;
        if (relay->pulse_duration_ms != 0u) {
            relay->deadline_ms = now_ms + relay->pulse_duration_ms;
            relay->mode = BIRELAY_MODE_PULSE_HOLD;
        } else {
            relay->mode = BIRELAY_MODE_IDLE;
        }
        break;
    case BIRELAY_MODE_PULSE_HOLD:
        begin_coil_pulse(relay, false, now_ms);
        relay->mode = BIRELAY_MODE_PULSE_RESET;
        break;
    case BIRELAY_MODE_PULSE_RESET:
        write_coils(relay, false, false);
        relay->is_on = false;
        relay->mode = BIRELAY_MODE_IDLE;
        break;
    case BIRELAY_MODE_IDLE:
    default:
        return false;
    }
    return true;
}

#endif
