#include "frmewrk/can_transceiver.h"

#if defined(__ISO1050__) || defined(__sn65hvd230__)

#include "hardware/gpio.h"

static bool type_enabled(can_transceiver_type_t type)
{
    switch (type) {
    case CAN_TRANSCEIVER_ISO1050:
#ifdef __ISO1050__
        return true;
#else
        return false;
#endif
    case CAN_TRANSCEIVER_SN65HVD230:
#ifdef __sn65hvd230__
        return true;
#else
        return false;
#endif
    default:
        return false;
    }
}

bool can_transceiver_init(can_transceiver_t *transceiver,
                          const can_transceiver_config_t *config)
{
    if (transceiver == NULL) {
        return false;
    }
    transceiver->initialized = false;
    if (config == NULL || !type_enabled(config->type)) {
        return false;
    }

    if (config->type == CAN_TRANSCEIVER_SN65HVD230) {
        if (!gpio_is_valid(config->rs_pin)) {
            return false;
        }
        gpio_init(config->rs_pin);
        gpio_put(config->rs_pin, false);
        gpio_set_dir(config->rs_pin, GPIO_OUT);
    }

    transceiver->config = *config;
    transceiver->mode = CAN_TRANSCEIVER_NORMAL;
    transceiver->initialized = true;
    return true;
}

bool can_transceiver_set_mode(can_transceiver_t *transceiver,
                              can_transceiver_mode_t mode)
{
    if (transceiver == NULL || !transceiver->initialized ||
        (mode != CAN_TRANSCEIVER_NORMAL &&
         mode != CAN_TRANSCEIVER_STANDBY)) {
        return false;
    }
    if (transceiver->config.type == CAN_TRANSCEIVER_ISO1050) {
        return mode == CAN_TRANSCEIVER_NORMAL;
    }

    gpio_put(transceiver->config.rs_pin,
             mode == CAN_TRANSCEIVER_STANDBY);
    transceiver->mode = mode;
    return true;
}

bool can_transceiver_deinit(can_transceiver_t *transceiver)
{
    if (transceiver == NULL || !transceiver->initialized) {
        return false;
    }
    if (!can_transceiver_set_mode(transceiver, CAN_TRANSCEIVER_NORMAL)) {
        return false;
    }
    transceiver->initialized = false;
    return true;
}

#endif
