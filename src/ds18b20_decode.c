#include "frmewrk/ds18b20.h"

#ifdef __DS18b20__

uint8_t ds18b20_crc8(const uint8_t *data, size_t length)
{
    uint8_t crc = 0u;
    if (data == NULL && length != 0u) {
        return 0u;
    }

    for (size_t i = 0u; i < length; ++i) {
        uint8_t value = data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            const uint8_t mix = (uint8_t)((crc ^ value) & 1u);
            crc >>= 1;
            if (mix != 0u) {
                crc ^= 0x8cu;
            }
            value >>= 1;
        }
    }
    return crc;
}

bool ds18b20_decode_scratchpad(const uint8_t scratchpad[9],
                               int32_t *temperature_milli_c)
{
    uint16_t raw;
    int32_t signed_raw;
    int32_t milli_c;

    if (scratchpad == NULL || temperature_milli_c == NULL ||
        ds18b20_crc8(scratchpad, 8u) != scratchpad[8]) {
        return false;
    }

    raw = (uint16_t)((uint16_t)scratchpad[1] << 8) | scratchpad[0];
    signed_raw = raw <= INT16_MAX ? (int32_t)raw : (int32_t)raw - 65536;
    milli_c = signed_raw * 625;
    *temperature_milli_c = milli_c >= 0
        ? (milli_c + 5) / 10 : (milli_c - 5) / 10;
    return true;
}

#endif
