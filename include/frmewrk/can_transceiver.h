#ifndef FRMEWRK_CAN_TRANSCEIVER_H
#define FRMEWRK_CAN_TRANSCEIVER_H

#include "frmewrk/config.h"

#if defined(__ISO1050__) || defined(__sn65hvd230__)

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    CAN_TRANSCEIVER_ISO1050,
    CAN_TRANSCEIVER_SN65HVD230
} can_transceiver_type_t;

typedef enum {
    CAN_TRANSCEIVER_NORMAL,
    CAN_TRANSCEIVER_STANDBY
} can_transceiver_mode_t;

typedef struct {
    can_transceiver_type_t type;
    uint8_t rs_pin;
} can_transceiver_config_t;

typedef struct {
    can_transceiver_config_t config;
    can_transceiver_mode_t mode;
    bool initialized;
} can_transceiver_t;

bool can_transceiver_init(can_transceiver_t *transceiver,
                          const can_transceiver_config_t *config);
bool can_transceiver_set_mode(can_transceiver_t *transceiver,
                              can_transceiver_mode_t mode);
bool can_transceiver_deinit(can_transceiver_t *transceiver);

#endif

#endif
