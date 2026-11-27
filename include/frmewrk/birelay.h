#ifndef FRMEWRK_BIRELAY_H
#define FRMEWRK_BIRELAY_H

#include "frmewrk/config.h"

#ifdef __BIRELAY__

#include <stdbool.h>
#include <stdint.h>

#define BIRELAY_MIN_PULSE_MS 100u
#define BIRELAY_MAX_PULSE_MS 300000u
#define BIRELAY_MIN_COIL_MS 10u
#define BIRELAY_MAX_COIL_MS 1000u

typedef enum {
    BIRELAY_MODE_IDLE = 0,
    BIRELAY_MODE_TIMER,
    BIRELAY_MODE_COIL_PULSE,
    BIRELAY_MODE_PULSE_HOLD,
    BIRELAY_MODE_PULSE_RESET
} birelay_mode_t;

typedef struct {
    uint32_t deadline_ms;
    uint32_t pulse_duration_ms;
    uint32_t coil_pulse_ms;
    uint8_t set_gpio;
    uint8_t reset_gpio;
    birelay_mode_t mode;
    bool active_high;
    bool is_on;
    bool pending_target_on;
    bool initialized;
} birelay_t;

bool birelay_init(birelay_t *relay, uint32_t set_gpio, uint32_t reset_gpio,
                  bool active_high, bool initial_on,
                  uint32_t coil_pulse_ms);
void birelay_deinit(birelay_t *relay);
bool birelay_set(birelay_t *relay, bool on, uint32_t now_ms);
bool birelay_pulse(birelay_t *relay, uint32_t duration_ms, uint32_t now_ms);
bool birelay_schedule(birelay_t *relay, bool target_on, uint32_t delay_ms,
                      uint32_t now_ms);
bool birelay_process(birelay_t *relay, uint32_t now_ms);

#endif

#endif
