#ifndef FRMEWRK_WLAN_CYW43439_H
#define FRMEWRK_WLAN_CYW43439_H

#include "frmewrk/config.h"

#if defined(__WLAN_CYW43439__) || defined(__WIFI__)

#include <stdbool.h>
#include <stdint.h>

bool wlan_cyw43439_init(void);
bool wlan_cyw43439_connect(const char *ssid, const char *password,
                           uint32_t authentication, uint32_t timeout_ms);
bool wlan_cyw43439_is_connected(void);
bool wlan_cyw43439_set_led(bool enabled);
bool wlan_cyw43439_deinit(void);

#endif

#endif
