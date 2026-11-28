#include "frmewrk/hal.h"

#ifdef __HAL__

#include <stddef.h>
#include <string.h>

hal_status_t hal_init(hal_t *hal)
{
    if (hal == NULL) {
        return HAL_ERROR;
    }
    memset(hal, 0, sizeof(*hal));
    hal->initialized = true;
    return HAL_OK;
}

hal_status_t hal_i2c_read(hal_t *hal, uint8_t address,
                          uint8_t *data, size_t length)
{
    if (hal == NULL || !hal->initialized ||
        data == NULL || length == 0u ||
        hal->i2c_read == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->i2c_read(hal->i2c_context, address, data, length);
}

hal_status_t hal_i2c_write(hal_t *hal, uint8_t address,
                           const uint8_t *data, size_t length)
{
    if (hal == NULL || !hal->initialized ||
        data == NULL || length == 0u ||
        hal->i2c_write == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->i2c_write(hal->i2c_context, address, data, length);
}

hal_status_t hal_spi_transfer(hal_t *hal, const uint8_t *tx,
                              uint8_t *rx, size_t length)
{
    if (hal == NULL || !hal->initialized ||
        rx == NULL || length == 0u ||
        hal->spi_transfer == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->spi_transfer(hal->spi_context, tx, rx, length);
}

hal_status_t hal_imu_read(hal_t *hal, hal_imu_sample_t *sample)
{
    if (hal == NULL || !hal->initialized ||
        sample == NULL || hal->imu_read == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->imu_read(hal->imu_context, sample);
}

hal_status_t hal_wlan_connect(hal_t *hal, const char *ssid,
                              const char *password)
{
    if (hal == NULL || !hal->initialized ||
        ssid == NULL || password == NULL ||
        hal->wlan_connect == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->wlan_connect(hal->wlan_context, ssid, password);
}

hal_status_t hal_wifi_connect(hal_t *hal, const char *ssid,
                              const char *password)
{
    if (hal == NULL || !hal->initialized ||
        ssid == NULL || password == NULL ||
        hal->wifi_connect == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->wifi_connect(hal->wifi_context, ssid, password);
}

hal_status_t hal_softuart_write(hal_t *hal, uint8_t channel,
                                const uint8_t *data, size_t length)
{
    if (hal == NULL || !hal->initialized ||
        data == NULL || length == 0u ||
        hal->softuart_write == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->softuart_write(hal->softuart_context, channel,
                               data, length);
}

hal_status_t hal_softuart_read(hal_t *hal, uint8_t channel,
                               uint8_t *data, size_t capacity,
                               size_t *length)
{
    if (hal == NULL || !hal->initialized ||
        data == NULL || capacity == 0u || length == NULL ||
        hal->softuart_read == NULL) {
        return HAL_UNSUPPORTED;
    }
    return hal->softuart_read(hal->softuart_context, channel,
                              data, capacity, length);
}

#endif
