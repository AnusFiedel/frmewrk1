#include "frmewrk/pn532.h"

#ifdef __PN532__

#include <stddef.h>
#include <string.h>

#define PN532_I2C_ADDRESS 0x24u
#define PN532_PREAMBLE 0x00u
#define PN532_START 0x00u
#define PN532_START_CODE 0xffu

static bool pn532_write_frame(pn532_t *nfc, uint8_t command,
                              const uint8_t *parameters, uint8_t length)
{
    uint8_t frame[64];
    if (length > 61u) {
        return false;
    }
    frame[0] = 0x00u;
    frame[1] = 0x00u;
    frame[2] = 0xffu;
    frame[3] = (uint8_t)(length + 2u);
    frame[4] = (uint8_t)(~frame[3] + 1u);
    frame[5] = 0xd4u;
    frame[6] = command;
    uint8_t checksum = (uint8_t)(0xd4u + command);
    for (uint8_t i = 0u; i < length; ++i) {
        frame[7u + i] = parameters[i];
        checksum = (uint8_t)(checksum + parameters[i]);
    }
    const uint8_t post = (uint8_t)(-((uint8_t)checksum));
    frame[7u + length] = post;
    frame[8u + length] = 0x00u;
    return nfc->write(nfc->bus_context, nfc->address, frame,
                      (uint8_t)(9u + length));
}

static bool pn532_read_frame(pn532_t *nfc, uint8_t *data, uint8_t length)
{
    uint8_t frame[64];
    if (length > 54u ||
        !nfc->read(nfc->bus_context, nfc->address, frame,
                   (uint8_t)(length + 10u))) {
        return false;
    }
    if (frame[0] != 0x01u || frame[1] != 0x00u ||
        frame[2] != 0x00u || frame[3] != 0x00u ||
        frame[4] != 0xffu) {
        return false;
    }
    const uint8_t frame_length = frame[5];
    const uint8_t length_check = frame[6];
    if (frame_length != length + 2u ||
        length_check != (uint8_t)(0x100u - frame_length) ||
        frame[7] != 0xd5u) {
        return false;
    }
    for (uint8_t i = 0u; i < length; ++i) {
        data[i] = frame[9u + i];
    }
    return true;
}

bool pn532_init(pn532_t *nfc, uint8_t address,
                i2c_raw_read_fn read, i2c_raw_write_fn write,
                void *bus_context)
{
    if (nfc == NULL || address != PN532_I2C_ADDRESS ||
        read == NULL || write == NULL) {
        return false;
    }
    *nfc = (pn532_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .address = address
    };

    nfc->initialized = pn532_sam_config(nfc);
    return nfc->initialized;
}

bool pn532_get_firmware_version(pn532_t *nfc, uint32_t *version)
{
    uint8_t response[4];
    if (nfc == NULL || !nfc->initialized || version == NULL ||
        !pn532_write_frame(nfc, 0x02u, NULL, 0u) ||
        !pn532_read_frame(nfc, response, 4u)) {
        return false;
    }
    *version = (uint32_t)response[0] << 24 |
        (uint32_t)response[1] << 16 |
        (uint32_t)response[2] << 8 |
        response[3];
    return true;
}

bool pn532_sam_config(pn532_t *nfc)
{
    uint8_t response;
    const uint8_t parameters[3] = {0x01u, 0x14u, 0x01u};
    return nfc != NULL &&
        pn532_write_frame(nfc, 0x14u, parameters,
                          (uint8_t)sizeof(parameters)) &&
        pn532_read_frame(nfc, &response, 1u);
}

bool pn532_in_list_passive(pn532_t *nfc, pn532_target_t *target)
{
    uint8_t response[20];
    const uint8_t parameters[2] = {0x01u, 0x00u};
    if (nfc == NULL || !nfc->initialized || target == NULL ||
        !pn532_write_frame(nfc, 0x4au, parameters,
                           (uint8_t)sizeof(parameters)) ||
        !pn532_read_frame(nfc, response, 20u) ||
        response[0] == 0u) {
        return false;
    }

    const uint8_t uid_length =
        response[0] == 0u ? 0u : response[5];
    if (uid_length == 0u || uid_length > sizeof(target->uid)) {
        return false;
    }
    memset(target, 0, sizeof(*target));
    target->uid_length = uid_length;
    memcpy(target->uid, &response[6], uid_length);
    target->sak = response[4];
    return true;
}

#endif
