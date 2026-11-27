#include "frmewrk/wlan_cyw43439.h"

#if defined(__WLAN_CYW43439__) || defined(__WIFI__)

#include "cyw43.h"
#include "pico/cyw43_arch.h"

#include <stddef.h>
#include <string.h>

static bool initialized;

bool wlan_cyw43439_init(void)
{
    if (initialized || cyw43_arch_init() != 0) {
        return false;
    }
    cyw43_arch_enable_sta_mode();
    initialized = true;
    return true;
}

bool wlan_cyw43439_connect(const char *ssid, const char *password,
                           uint32_t authentication, uint32_t timeout_ms)
{
    if (!initialized || ssid == NULL || password == NULL ||
        timeout_ms == 0u) {
        return false;
    }

    const size_t ssid_length = strlen(ssid);
    const size_t password_length = strlen(password);
    if (ssid_length == 0u || ssid_length > 32u ||
        password_length > 63u) {
        return false;
    }

    return cyw43_arch_wifi_connect_timeout_ms(
        ssid, password, authentication, timeout_ms) == 0;
}

bool wlan_cyw43439_is_connected(void)
{
    return initialized &&
        cyw43_wifi_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP;
}

bool wlan_cyw43439_set_led(bool enabled)
{
    if (!initialized) {
        return false;
    }
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, enabled);
    return true;
}

bool wlan_cyw43439_deinit(void)
{
    if (!initialized) {
        return false;
    }
    cyw43_arch_deinit();
    initialized = false;
    return true;
}

#endif
