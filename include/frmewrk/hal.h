#ifndef FRMEWRK_HAL_H
#define FRMEWRK_HAL_H

#include "frmewrk/config.h"

#ifdef __HAL__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    HAL_OK = 0,
    HAL_ERROR = -1,
    HAL_BUSY = -2,
    HAL_TIMEOUT = -3,
    HAL_UNSUPPORTED = -4
} hal_status_t;

typedef struct {
    int32_t x_milli;
    int32_t y_milli;
    int32_t z_milli;
} hal_imu_sample_t;

typedef hal_status_t (*hal_i2c_read_fn)(void *context, uint8_t address,
                                        uint8_t *data, size_t length);
typedef hal_status_t (*hal_i2c_write_fn)(void *context, uint8_t address,
                                         const uint8_t *data, size_t length);
typedef hal_status_t (*hal_spi_transfer_fn)(void *context,
                                            const uint8_t *tx,
                                            uint8_t *rx, size_t length);
typedef hal_status_t (*hal_imu_read_fn)(void *context,
                                        hal_imu_sample_t *sample);
typedef hal_status_t (*hal_wlan_connect_fn)(void *context,
                                            const char *ssid,
                                            const char *password);
typedef hal_status_t (*hal_wifi_connect_fn)(void *context,
                                            const char *ssid,
                                            const char *password);
typedef hal_status_t (*hal_softuart_write_fn)(void *context,
                                              uint8_t channel,
                                              const uint8_t *data,
                                              size_t length);
typedef hal_status_t (*hal_softuart_read_fn)(void *context,
                                             uint8_t channel,
                                             uint8_t *data,
                                             size_t capacity,
                                             size_t *length);

typedef struct {
    hal_i2c_read_fn i2c_read;
    hal_i2c_write_fn i2c_write;
    hal_spi_transfer_fn spi_transfer;
    hal_imu_read_fn imu_read;
    hal_wlan_connect_fn wlan_connect;
    hal_wifi_connect_fn wifi_connect;
    hal_softuart_write_fn softuart_write;
    hal_softuart_read_fn softuart_read;
    void *i2c_context;
    void *spi_context;
    void *imu_context;
    void *wlan_context;
    void *wifi_context;
    void *softuart_context;
    bool initialized;
} hal_t;

hal_status_t hal_init(hal_t *hal);
hal_status_t hal_i2c_read(hal_t *hal, uint8_t address,
                          uint8_t *data, size_t length);
hal_status_t hal_i2c_write(hal_t *hal, uint8_t address,
                           const uint8_t *data, size_t length);
hal_status_t hal_spi_transfer(hal_t *hal, const uint8_t *tx,
                              uint8_t *rx, size_t length);
hal_status_t hal_imu_read(hal_t *hal, hal_imu_sample_t *sample);
hal_status_t hal_wlan_connect(hal_t *hal, const char *ssid,
                              const char *password);
hal_status_t hal_wifi_connect(hal_t *hal, const char *ssid,
                              const char *password);
hal_status_t hal_softuart_write(hal_t *hal, uint8_t channel,
                                const uint8_t *data, size_t length);
hal_status_t hal_softuart_read(hal_t *hal, uint8_t channel,
                               uint8_t *data, size_t capacity,
                               size_t *length);

#endif

#endif
