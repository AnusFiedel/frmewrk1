#include "frmewrk/pwm_motor.h"

#ifdef __PWM_MOTOR__

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "pico/stdlib.h"

#include <stddef.h>

#define PWM_MOTOR_MIN_FREQUENCY_HZ 100u
#define PWM_MOTOR_MAX_FREQUENCY_HZ 20000u
#define PWM_MOTOR_MAX_WRAP UINT16_MAX

static uint8_t slice_channels[NUM_PWM_SLICES];
static uint32_t slice_frequencies[NUM_PWM_SLICES];
static uint16_t slice_wraps[NUM_PWM_SLICES];

bool pwm_motor_init(pwm_motor_t *motor, uint8_t pwm_pin,
                    uint8_t direction_a_pin, uint8_t direction_b_pin,
                    uint32_t frequency_hz)
{
    if (motor == NULL || !gpio_is_valid(pwm_pin) ||
        !gpio_is_valid(direction_a_pin) || !gpio_is_valid(direction_b_pin) ||
        pwm_pin == direction_a_pin || pwm_pin == direction_b_pin ||
        direction_a_pin == direction_b_pin ||
        frequency_hz < PWM_MOTOR_MIN_FREQUENCY_HZ ||
        frequency_hz > PWM_MOTOR_MAX_FREQUENCY_HZ) {
        return false;
    }

    const uint32_t system_clock_hz = clock_get_hz(clk_sys);
    if (system_clock_hz == 0u) {
        return false;
    }

    const uint slice = pwm_gpio_to_slice_num(pwm_pin);
    const uint channel = pwm_gpio_to_channel(pwm_pin);
    const uint8_t channel_mask = (uint8_t)(1u << channel);
    if ((slice_channels[slice] & channel_mask) != 0u) {
        return false;
    }

    uint32_t counter_period = system_clock_hz / frequency_hz;
    if (counter_period > (uint32_t)PWM_MOTOR_MAX_WRAP + 1u) {
        counter_period = (uint32_t)PWM_MOTOR_MAX_WRAP + 1u;
    }
    if (counter_period < 2u) {
        return false;
    }
    const uint16_t wrap = (uint16_t)(counter_period - 1u);
    const float divider = (float)system_clock_hz /
        ((float)frequency_hz * (float)counter_period);
    if (divider < 1.0f || divider > 255.0f) {
        return false;
    }

    if (slice_channels[slice] != 0u) {
        if (slice_frequencies[slice] != frequency_hz ||
            slice_wraps[slice] != wrap) {
            return false;
        }
    } else {
        pwm_config config = pwm_get_default_config();
        pwm_config_set_clkdiv(&config, divider);
        pwm_config_set_wrap(&config, wrap);
        (void)pwm_init(slice, &config, true);
        slice_frequencies[slice] = frequency_hz;
        slice_wraps[slice] = wrap;
    }

    gpio_init(direction_a_pin);
    gpio_set_dir(direction_a_pin, GPIO_OUT);
    gpio_put(direction_a_pin, 0u);
    gpio_init(direction_b_pin);
    gpio_set_dir(direction_b_pin, GPIO_OUT);
    gpio_put(direction_b_pin, 0u);
    gpio_set_function(pwm_pin, GPIO_FUNC_PWM);
    pwm_set_gpio_level(pwm_pin, 0u);
    slice_channels[slice] |= channel_mask;

    *motor = (pwm_motor_t) {
        .pwm_pin = pwm_pin,
        .direction_a_pin = direction_a_pin,
        .direction_b_pin = direction_b_pin,
        .pwm_slice = (uint8_t)slice,
        .pwm_channel = (uint8_t)channel,
        .pwm_wrap = wrap,
        .frequency_hz = frequency_hz,
        .initialized = true
    };
    return true;
}

bool pwm_motor_set_speed(pwm_motor_t *motor, int16_t speed_permille)
{
    if (motor == NULL || !motor->initialized ||
        speed_permille < -1000 || speed_permille > 1000) {
        return false;
    }
    if (speed_permille == 0) {
        return pwm_motor_stop(motor, PWM_MOTOR_STOP_COAST);
    }

    const int8_t direction = speed_permille > 0 ? 1 : -1;
    if (motor->zero_pending ||
        (motor->direction != 0 && motor->direction != direction)) {
        pwm_set_gpio_level(motor->pwm_pin, 0u);
        gpio_put(motor->direction_a_pin, 0u);
        gpio_put(motor->direction_b_pin, 0u);
        busy_wait_us_32((1000000u + motor->frequency_hz - 1u) /
                        motor->frequency_hz);
        motor->zero_pending = false;
    }

    gpio_put(motor->direction_a_pin, direction > 0 ? 1u : 0u);
    gpio_put(motor->direction_b_pin, direction < 0 ? 1u : 0u);
    motor->direction = direction;

    const uint32_t magnitude =
        speed_permille > 0 ? (uint32_t)speed_permille
                           : (uint32_t)(-(int32_t)speed_permille);
    const uint32_t period = (uint32_t)motor->pwm_wrap + 1u;
    uint32_t level = (magnitude * period + 500u) / 1000u;
    if (level > motor->pwm_wrap) {
        level = motor->pwm_wrap;
    }
    pwm_set_gpio_level(motor->pwm_pin, (uint16_t)level);
    return true;
}

bool pwm_motor_stop(pwm_motor_t *motor, pwm_motor_stop_mode_t mode)
{
    if (motor == NULL || !motor->initialized ||
        (mode != PWM_MOTOR_STOP_COAST && mode != PWM_MOTOR_STOP_BRAKE)) {
        return false;
    }

    pwm_set_gpio_level(motor->pwm_pin, 0u);
    const bool brake = mode == PWM_MOTOR_STOP_BRAKE;
    gpio_put(motor->direction_a_pin, brake ? 1u : 0u);
    gpio_put(motor->direction_b_pin, brake ? 1u : 0u);
    motor->direction = 0;
    motor->zero_pending = true;
    return true;
}

void pwm_motor_deinit(pwm_motor_t *motor)
{
    if (motor == NULL || !motor->initialized) {
        return;
    }

    (void)pwm_motor_stop(motor, PWM_MOTOR_STOP_COAST);
    const uint8_t channel_mask =
        (uint8_t)(1u << motor->pwm_channel);
    slice_channels[motor->pwm_slice] &= (uint8_t)~channel_mask;
    gpio_set_function(motor->pwm_pin, GPIO_FUNC_SIO);
    gpio_set_dir(motor->pwm_pin, GPIO_OUT);
    gpio_put(motor->pwm_pin, 0u);
    gpio_put(motor->direction_a_pin, 0u);
    gpio_put(motor->direction_b_pin, 0u);
    if (slice_channels[motor->pwm_slice] == 0u) {
        pwm_set_enabled(motor->pwm_slice, false);
        slice_frequencies[motor->pwm_slice] = 0u;
        slice_wraps[motor->pwm_slice] = 0u;
    }
    motor->initialized = false;
}

#endif
