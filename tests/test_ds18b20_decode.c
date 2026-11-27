#include "frmewrk/ds18b20.h"

#include <assert.h>

#ifdef __DS18b20__

static void test_crc_vector(void)
{
    static const uint8_t input[] = "123456789";
    assert(ds18b20_crc8(input, sizeof(input) - 1u) == 0xa1u);
}

static void test_scratchpad_temperature_and_crc(void)
{
    uint8_t scratchpad[9] = {0x91u, 0x01u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    int32_t temperature_milli_c = 0;
    scratchpad[8] = ds18b20_crc8(scratchpad, 8u);
    assert(ds18b20_decode_scratchpad(scratchpad, &temperature_milli_c));
    assert(temperature_milli_c == 25063);

    scratchpad[0] = 0x60u;
    scratchpad[1] = 0xffu;
    scratchpad[8] = ds18b20_crc8(scratchpad, 8u);
    assert(ds18b20_decode_scratchpad(scratchpad, &temperature_milli_c));
    assert(temperature_milli_c == -10000);

    scratchpad[8] ^= 1u;
    assert(!ds18b20_decode_scratchpad(scratchpad, &temperature_milli_c));
}

int main(void)
{
    test_crc_vector();
    test_scratchpad_temperature_and_crc();
    return 0;
}

#endif
