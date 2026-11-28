#ifndef FRMEWRK_PN532_H
#define FRMEWRK_PN532_H

#include "frmewrk/config.h"

#ifdef __PN532__

#include "frmewrk/i2c_registers.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    i2c_raw_read_fn read;
    i2c_raw_write_fn write;
    void *bus_context;
    uint8_t address;
    bool initialized;
} pn532_t;

typedef struct {
    uint8_t uid[7];
    uint8_t uid_length;
    uint8_t sak;
} pn532_target_t;

bool pn532_init(pn532_t *nfc, uint8_t address,
                i2c_raw_read_fn read, i2c_raw_write_fn write,
                void *bus_context);
bool pn532_get_firmware_version(pn532_t *nfc, uint32_t *version);
bool pn532_sam_config(pn532_t *nfc);
bool pn532_in_list_passive(pn532_t *nfc, pn532_target_t *target);

#endif

#endif
