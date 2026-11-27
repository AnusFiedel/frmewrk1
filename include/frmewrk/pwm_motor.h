#ifndef FRMEWRK_PWM_MOTOR_H
#define FRMEWRK_PWM_MOTOR_H

#include "frmewrk/config.h"

#ifdef __PWM_MOTOR__

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PWM_MOTOR_STOP_COAST,
    PWM_MOTOR_STOP_BRAKE
} pwm_motor_stop_mode_t;

typedef struct {
    uint8_t pwm_pin;
    uint8_t direction_a_pin;
    uint8_t direction_b_pin;
    uint8_t pwm_slice;
    uint8_t pwm_channel;
    uint16_t pwm_wrap;
    uint32_t frequency_hz;
    int8_t direction;
    bool zero_pending;
    bool initialized;
} pwm_motor_t;

bool pwm_motor_init(pwm_motor_t *motor, uint8_t pwm_pin,
                    uint8_t direction_a_pin, uint8_t direction_b_pin,
                    uint32_t frequency_hz);
bool pwm_motor_set_speed(pwm_motor_t *motor, int16_t speed_permille);
bool pwm_motor_stop(pwm_motor_t *motor, pwm_motor_stop_mode_t mode);
void pwm_motor_deinit(pwm_motor_t *motor);

#endif

#endif
