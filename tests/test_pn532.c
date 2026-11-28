#include "frmewrk/pn532.h"

#include <assert.h>
#include <string.h>

#ifdef __PN532__

typedef struct {
    unsigned int reads;
    unsigned int writes;
} pn532_test_bus_t;

static bool fake_read(void *context, uint8_t address, uint8_t *data,
                      uint8_t length)
{
    pn532_test_bus_t *bus = context;
    assert(address == PN532_I2C_ADDRESS);
    ++bus->reads;
    memset(data, 0, length);
    data[0] = 0x01u;
    data[1] = 0x00u;
    data[2] = 0x00u;
    data[3] = 0x00u;
    data[4] = 0xffu;
    if (length == 11u) {
        data[5] = 0x03u;
        data[6] = 0xfdu;
        data[7] = 0xd5u;
        data[8] = 0x15u;
        data[9] = 0x00u;
    } else {
        data[5] = 0x06u;
        data[6] = 0xfau;
        data[7] = 0xd5u;
        data[8] = 0x03u;
        data[9] = 0x32u;
        data[10] = 0x01u;
        data[11] = 0x06u;
        data[12] = 0x07u;
    }
    return true;
}

static bool fake_write(void *context, uint8_t address, const uint8_t *data,
                       uint8_t length)
{
    pn532_test_bus_t *bus = context;
    assert(address == PN532_I2C_ADDRESS);
    assert(data != 0);
    assert(length >= 9u);
    ++bus->writes;
    return true;
}

int main(void)
{
    pn532_test_bus_t bus = {0};
    pn532_t nfc;
    assert(pn532_init(&nfc, PN532_I2C_ADDRESS,
                      fake_read, fake_write, &bus));
    uint32_t version;
    assert(pn532_get_firmware_version(&nfc, &version));
    assert(version == UINT32_C(0x32010607));
    return 0;
}

#endif
