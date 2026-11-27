#include "frmewrk/dht.h"

#include <assert.h>

#if defined(__DHT11__) || defined(__DHT22__)

static void test_dht11_decode(void)
{
#ifdef __DHT11__
    const uint8_t bytes[5] = {55u, 5u, 23u, 2u, 85u};
    dht_sample_t sample;
    assert(dht_decode_frame(DHT_MODEL_11, bytes, &sample));
    assert(sample.humidity_centi_percent == 5550u);
    assert(sample.temperature_centi_c == 2320);
#endif
}

static void test_dht22_signed_decode(void)
{
#ifdef __DHT22__
    const uint8_t bytes[5] = {0x02u, 0x00u, 0x80u, 0xfau, 0x7cu};
    dht_sample_t sample;
    assert(dht_decode_frame(DHT_MODEL_22, bytes, &sample));
    assert(sample.humidity_centi_percent == 5120u);
    assert(sample.temperature_centi_c == -2500);
#endif
}

static void test_bad_checksum_and_range(void)
{
    dht_sample_t sample;
#ifdef __DHT11__
    uint8_t dht11_bytes[5] = {55u, 0u, 23u, 0u, 79u};
    assert(!dht_decode_frame(DHT_MODEL_11, dht11_bytes, &sample));
    dht11_bytes[0] = 101u;
    dht11_bytes[4] = 124u;
    assert(!dht_decode_frame(DHT_MODEL_11, dht11_bytes, &sample));
#endif
#ifdef __DHT22__
    const uint8_t dht22_bytes[5] = {0x03u, 0xe9u, 0u, 0u, 0xecu};
    assert(!dht_decode_frame(DHT_MODEL_22, dht22_bytes, &sample));
#endif
}

int main(void)
{
    test_dht11_decode();
    test_dht22_signed_decode();
    test_bad_checksum_and_range();
    return 0;
}

#endif
