#ifndef FRMEWRK_WIFI_H
#define FRMEWRK_WIFI_H

#include "frmewrk/config.h"

#ifdef __WIFI__

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    WIFI_AUTH_OPEN = 0,
    WIFI_AUTH_WPA_TKIP_PSK,
    WIFI_AUTH_WPA2_AES_PSK,
    WIFI_AUTH_WPA2_MIXED_PSK
} wifi_authentication_t;

bool wifi_init(void);
bool wifi_connect(const char *ssid, const char *password,
                  wifi_authentication_t authentication,
                  uint32_t timeout_ms);
bool wifi_is_connected(void);
bool wifi_deinit(void);

#endif

#endif
