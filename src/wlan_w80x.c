#include "frmewrk/wlan_w80x.h"

#ifdef __WLAN_W80x__

#include <stddef.h>
#include <stdio.h>
#include <string.h>

bool wlan_w80x_init(wlan_w80x_t *wlan, wlan_w80x_command_fn execute,
                    void *context)
{
    if (wlan == NULL || execute == NULL) {
        return false;
    }
    *wlan = (wlan_w80x_t) {
        .execute = execute,
        .context = context
    };
    char response[96];
    if (!execute(context, "AT+WJAP?", response, (uint16_t)sizeof(response))) {
        return false;
    }
    wlan->initialized = true;
    return true;
}

bool wlan_w80x_connect(wlan_w80x_t *wlan, const char *ssid,
                       const char *password, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (wlan == NULL || !wlan->initialized ||
        ssid == NULL || password == NULL || timeout_ms == 0u ||
        strlen(ssid) > 64u || strlen(password) > 64u) {
        return false;
    }
    char command[160];
    const int length = snprintf(command, sizeof(command),
                                "AT+WJAP=%s,%s", ssid, password);
    if (length < 0 || (size_t)length >= sizeof(command)) {
        return false;
    }
    char response[96];
    if (!wlan->execute(wlan->context, command, response,
                       (uint16_t)sizeof(response))) {
        return false;
    }
    wlan->connected = strstr(response, "OK") != NULL;
    return wlan->connected;
}

bool wlan_w80x_is_connected(const wlan_w80x_t *wlan)
{
    return wlan != NULL && wlan->initialized && wlan->connected;
}

void wlan_w80x_set_connected(wlan_w80x_t *wlan, bool connected)
{
    if (wlan != NULL) {
        wlan->connected = connected;
    }
}

bool wlan_w80x_deinit(wlan_w80x_t *wlan)
{
    if (wlan == NULL || !wlan->initialized) {
        return false;
    }
    char response[96];
    const bool stopped =
        wlan->execute(wlan->context, "AT+WJAP=0",
                      response, (uint16_t)sizeof(response));
    wlan->connected = false;
    wlan->initialized = false;
    return stopped;
}

#endif
