#include "frmewrk/stepper.h"

#ifdef __PICO__
#if defined(__A4988__) || defined(__DRV8825__)

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <stddef.h>

#define STEPPER_STEP_PULSE_US 3u
#define STEPPER_DIRECTION_SETUP_US 5u

static bool pins_valid(const stepper_pins_t *pins)
{
    const uint8_t all_pins[] = {
        pins->step_pin, pins->direction_pin, pins->enable_pin,
        pins->mode_pins[0], pins->mode_pins[1], pins->mode_pins[2]
    };
    bool any_mode_pin = false;
    bool all_mode_pins = true;

    if (!gpio_is_valid(pins->step_pin) ||
        !gpio_is_valid(pins->direction_pin)) {
        return false;
    }

    for (size_t i = 2u; i < sizeof(all_pins) / sizeof(all_pins[0]); ++i) {
        if (all_pins[i] != STEPPER_NO_PIN) {
            if (!gpio_is_valid(all_pins[i])) {
                return false;
            }
            if (i < 3u) {
                continue;
            }
            any_mode_pin = true;
        } else if (i >= 3u) {
            all_mode_pins = false;
        }
    }
    if (any_mode_pin != all_mode_pins) {
        return false;
    }

    for (size_t i = 0u; i < sizeof(all_pins) / sizeof(all_pins[0]); ++i) {
        if (all_pins[i] == STEPPER_NO_PIN) {
            continue;
        }
        for (size_t j = i + 1u; j < sizeof(all_pins) / sizeof(all_pins[0]); ++j) {
            if (all_pins[i] == all_pins[j]) {
                return false;
            }
        }
    }
    return true;
}

static bool init_motor(stepper_t *motor, const stepper_pins_t *pins,
                       stepper_driver_t driver)
{
    if (motor == NULL || pins == NULL || !pins_valid(pins)) {
        return false;
    }

    *motor = (stepper_t) {
        .pins = *pins,
        .driver = driver,
        .microstep = STEPPER_MICROSTEP_FULL,
        .enabled = pins->enable_pin == STEPPER_NO_PIN,
        .initialized = true
    };

    gpio_init(pins->step_pin);
    gpio_set_dir(pins->step_pin, GPIO_OUT);
    gpio_put(pins->step_pin, false);
    gpio_init(pins->direction_pin);
    gpio_set_dir(pins->direction_pin, GPIO_OUT);
    gpio_put(pins->direction_pin, !pins->direction_positive_high);

    if (pins->enable_pin != STEPPER_NO_PIN) {
        gpio_init(pins->enable_pin);
        gpio_set_dir(pins->enable_pin, GPIO_OUT);
        gpio_put(pins->enable_pin, pins->enable_active_low);
    }
    for (uint8_t index = 0u; index < 3u; ++index) {
        if (pins->mode_pins[index] != STEPPER_NO_PIN) {
            gpio_init(pins->mode_pins[index]);
            gpio_set_dir(pins->mode_pins[index], GPIO_OUT);
            gpio_put(pins->mode_pins[index], false);
        }
    }
    return true;
}

#ifdef __A4988__
bool stepper_a4988_init(stepper_t *motor, const stepper_pins_t *pins)
{
    return init_motor(motor, pins, STEPPER_DRIVER_A4988);
}
#endif

#ifdef __DRV8825__
bool stepper_drv8825_init(stepper_t *motor, const stepper_pins_t *pins)
{
    return init_motor(motor, pins, STEPPER_DRIVER_DRV8825);
}
#endif

static bool get_mode_pins(stepper_t *motor, stepper_microstep_t microstep,
                          bool levels[3])
{
    if (motor->driver == STEPPER_DRIVER_A4988) {
        switch (microstep) {
        case STEPPER_MICROSTEP_FULL:
            levels[0] = false; levels[1] = false; levels[2] = false;
            return true;
        case STEPPER_MICROSTEP_HALF:
            levels[0] = true; levels[1] = false; levels[2] = false;
            return true;
        case STEPPER_MICROSTEP_QUARTER:
            levels[0] = false; levels[1] = true; levels[2] = false;
            return true;
        case STEPPER_MICROSTEP_EIGHTH:
            levels[0] = true; levels[1] = true; levels[2] = false;
            return true;
        case STEPPER_MICROSTEP_SIXTEENTH:
            levels[0] = true; levels[1] = true; levels[2] = true;
            return true;
        default:
            return false;
        }
    }

    switch (microstep) {
    case STEPPER_MICROSTEP_FULL:
        levels[0] = false; levels[1] = false; levels[2] = false;
        return true;
    case STEPPER_MICROSTEP_HALF:
        levels[0] = true; levels[1] = false; levels[2] = false;
        return true;
    case STEPPER_MICROSTEP_QUARTER:
        levels[0] = false; levels[1] = true; levels[2] = false;
        return true;
    case STEPPER_MICROSTEP_EIGHTH:
        levels[0] = true; levels[1] = true; levels[2] = false;
        return true;
    case STEPPER_MICROSTEP_SIXTEENTH:
        levels[0] = false; levels[1] = false; levels[2] = true;
        return true;
    case STEPPER_MICROSTEP_THIRTY_SECOND:
        levels[0] = true; levels[1] = false; levels[2] = true;
        return true;
    default:
        return false;
    }
}

bool stepper_set_microstep(stepper_t *motor, stepper_microstep_t microstep)
{
    bool levels[3];
    if (motor == NULL || !motor->initialized || motor->moving ||
        motor->pins.mode_pins[0] == STEPPER_NO_PIN ||
        !get_mode_pins(motor, microstep, levels)) {
        return false;
    }

    for (uint8_t index = 0u; index < 3u; ++index) {
        gpio_put(motor->pins.mode_pins[index], levels[index]);
    }
    motor->microstep = microstep;
    return true;
}

static void set_enabled(stepper_t *motor, bool enabled)
{
    if (motor->pins.enable_pin != STEPPER_NO_PIN) {
        const bool pin_level = motor->pins.enable_active_low ? !enabled : enabled;
        gpio_put(motor->pins.enable_pin, pin_level);
    }
    motor->enabled = enabled;
}

bool stepper_enable(stepper_t *motor)
{
    if (motor == NULL || !motor->initialized || motor->moving) {
        return false;
    }
    set_enabled(motor, true);
    return true;
}

bool stepper_disable(stepper_t *motor)
{
    if (motor == NULL || !motor->initialized || motor->moving ||
        motor->pins.enable_pin == STEPPER_NO_PIN) {
        return false;
    }
    set_enabled(motor, false);
    return true;
}

bool stepper_move_steps(stepper_t *motor, int32_t steps,
                        uint32_t step_period_us)
{
    if (motor == NULL || !motor->initialized || !motor->enabled ||
        motor->moving || step_period_us < STEPPER_MIN_STEP_PERIOD_US) {
        return false;
    }
    if (steps == 0) {
        return true;
    }

    const bool positive = steps > 0;
    const uint32_t step_count = positive
        ? (uint32_t)steps : (uint32_t)(-(int64_t)steps);
    gpio_put(motor->pins.direction_pin,
             positive == motor->pins.direction_positive_high);
    busy_wait_us_32(STEPPER_DIRECTION_SETUP_US);

    motor->moving = true;
    for (uint32_t step = 0u; step < step_count; ++step) {
        gpio_put(motor->pins.step_pin, true);
        busy_wait_us_32(STEPPER_STEP_PULSE_US);
        gpio_put(motor->pins.step_pin, false);
        if (step + 1u < step_count) {
            busy_wait_us_32(step_period_us - STEPPER_STEP_PULSE_US);
        }
    }
    motor->moving = false;
    return true;
}

#endif
#endif
