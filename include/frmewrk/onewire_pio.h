#ifndef FRMEWRK_ONEWIRE_PIO_H
#define FRMEWRK_ONEWIRE_PIO_H

#include "frmewrk/config.h"

#ifdef __OW_PIO__

#include "hardware/pio.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_OW_PIO_INDEX
#define APP_OW_PIO_INDEX 1u
#endif
#ifndef APP_OW_PIO_STATE_MACHINE
#define APP_OW_PIO_STATE_MACHINE 0u
#endif
#ifndef APP_OW_PIO_GPIO
#define APP_OW_PIO_GPIO 2u
#endif

#if APP_OW_PIO_INDEX > 1u
#error "APP_OW_PIO_INDEX must be 0 or 1"
#endif
#if APP_OW_PIO_STATE_MACHINE > 3u
#error "APP_OW_PIO_STATE_MACHINE must be in the range 0-3"
#endif
#if APP_OW_PIO_GPIO > 29u
#error "APP_OW_PIO_GPIO must be in the range 0-29"
#endif

typedef struct onewire_pio {
    PIO pio;
    uint offset;
    uint8_t state_machine;
    uint8_t gpio_pin;
    bool initialized;
} onewire_pio_t;

/*
 * Requires an external pull-up to 3.3 V; the internal pull-up is supplemental.
 * Multiple buses on one PIO share its program and need distinct SMs and GPIOs.
 * Serialize init/deinit across instances and transfers on each bus.
 */
bool onewire_pio_init(onewire_pio_t *bus, PIO pio, uint8_t state_machine,
                      uint8_t gpio_pin);
bool onewire_pio_init_default(onewire_pio_t *bus);
/* Releases the PIO resources and leaves the GPIO as an unpulled SIO input. */
void onewire_pio_deinit(onewire_pio_t *bus);
bool onewire_pio_reset(onewire_pio_t *bus, bool *presence_detected);
bool onewire_pio_write_bit(onewire_pio_t *bus, bool value);
bool onewire_pio_read_bit(onewire_pio_t *bus, bool *value);
bool onewire_pio_write_byte(onewire_pio_t *bus, uint8_t value);
bool onewire_pio_read_byte(onewire_pio_t *bus, uint8_t *value);

#endif

#endif
