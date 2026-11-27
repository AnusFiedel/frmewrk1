#include "frmewrk/wifi.h"

#ifdef __WIFI__

#include "cyw43.h"
#include "frmewrk/wlan_cyw43439.h"

static bool map_authentication(wifi_authentication_t authentication,
                               uint32_t *cyw43_authentication)
{
    switch (authentication) {
    case WIFI_AUTH_OPEN:
        *cyw43_authentication = CYW43_AUTH_OPEN;
        return true;
    case WIFI_AUTH_WPA_TKIP_PSK:
        *cyw43_authentication = CYW43_AUTH_WPA_TKIP_PSK;
        return true;
    case WIFI_AUTH_WPA2_AES_PSK:
        *cyw43_authentication = CYW43_AUTH_WPA2_AES_PSK;
        return true;
    case WIFI_AUTH_WPA2_MIXED_PSK:
        *cyw43_authentication = CYW43_AUTH_WPA2_MIXED_PSK;
        return true;
    default:
        return false;
    }
}

bool wifi_init(void)
{
    return wlan_cyw43439_init();
}

bool wifi_connect(const char *ssid, const char *password,
                  wifi_authentication_t authentication,
                  uint32_t timeout_ms)
{
    uint32_t cyw43_authentication;
    if (!map_authentication(authentication, &cyw43_authentication)) {
        return false;
    }
    return wlan_cyw43439_connect(ssid, password, cyw43_authentication,
                                 timeout_ms);
}

bool wifi_is_connected(void)
{
    return wlan_cyw43439_is_connected();
}

bool wifi_deinit(void)
{
    return wlan_cyw43439_deinit();
}

#endif
