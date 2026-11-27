#include "frmewrk/dht.h"

#if defined(__DHT11__) || defined(__DHT22__) || defined(__DHTXX_PIO__)

bool dht_decode_frame(dht_model_t model, const uint8_t bytes[5],
                      dht_sample_t *sample)
{
    if (bytes == NULL || sample == NULL ||
        (uint8_t)(bytes[0] + bytes[1] + bytes[2] + bytes[3]) != bytes[4]) {
        return false;
    }

    dht_sample_t result;
    if (model == DHT_MODEL_11) {
#if !defined(__DHT11__) && !defined(__DHTXX_PIO__)
        return false;
#else
        if (bytes[1] > 9u || bytes[3] > 9u ||
            bytes[0] > 100u || bytes[2] > 50u) {
            return false;
        }
        result.humidity_centi_percent =
            (uint16_t)((uint16_t)bytes[0] * 100u + (uint16_t)bytes[1] * 10u);
        result.temperature_centi_c =
            (int16_t)((uint16_t)bytes[2] * 100u + (uint16_t)bytes[3] * 10u);
#endif
    } else if (model == DHT_MODEL_22) {
#if !defined(__DHT22__) && !defined(__DHTXX_PIO__)
        return false;
#else
        const uint16_t humidity =
            (uint16_t)((uint16_t)bytes[0] << 8) | bytes[1];
        const uint16_t raw_temperature =
            (uint16_t)((uint16_t)(bytes[2] & 0x7fu) << 8) | bytes[3];
        const int16_t temperature = (int16_t)raw_temperature;
        if (humidity > 1000u || raw_temperature > 800u) {
            return false;
        }
        result.humidity_centi_percent = (uint16_t)(humidity * 10u);
        result.temperature_centi_c = (int16_t)(temperature * 10);
        if ((bytes[2] & 0x80u) != 0u) {
            result.temperature_centi_c =
                (int16_t)-result.temperature_centi_c;
        }
#endif
    } else {
        return false;
    }

    *sample = result;
    return true;
}

#endif
