#include "frmewrk/lwip_enc28j60.h"

#ifdef __LWIP_ENC28J60__

#include "lwip/etharp.h"
#include "lwip/pbuf.h"

#include <string.h>

static err_t link_output(struct netif *netif, struct pbuf *packet)
{
    lwip_enc28j60_t *device = netif == NULL ? NULL : netif->state;
    if (device == NULL || !device->initialized || packet == NULL) {
        return ERR_IF;
    }
    if (packet->tot_len == 0u ||
        packet->tot_len > ENC28J60_MAX_FRAME_SIZE) {
        return ERR_BUF;
    }

    if (xSemaphoreTake(device->io_mutex, portMAX_DELAY) != pdTRUE) {
        return ERR_IF;
    }
    const u16_t copied = pbuf_copy_partial(
        packet, device->tx_frame, packet->tot_len, 0u);
    if (copied != packet->tot_len) {
        (void)xSemaphoreGive(device->io_mutex);
        return ERR_BUF;
    }
    const bool sent = enc28j60_send_frame(
        &device->controller, device->tx_frame, packet->tot_len);
    (void)xSemaphoreGive(device->io_mutex);
    return sent ? ERR_OK : ERR_IF;
}

static err_t netif_init(struct netif *netif)
{
    lwip_enc28j60_t *device = netif == NULL ? NULL : netif->state;
    if (device == NULL || device->io_mutex == NULL ||
        !enc28j60_init(&device->controller, &device->controller_config)) {
        return ERR_IF;
    }

    netif->name[0] = 'e';
    netif->name[1] = 'n';
    netif->hwaddr_len = 6u;
    memcpy(netif->hwaddr, device->controller_config.mac_address,
           netif->hwaddr_len);
    netif->mtu = 1500u;
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;
    netif->output = etharp_output;
    netif->linkoutput = link_output;
    device->netif = netif;
    device->initialized = true;
    return ERR_OK;
}

err_t lwip_enc28j60_add(
    struct netif *netif, lwip_enc28j60_t *device,
    const enc28j60_config_t *controller_config, const ip4_addr_t *ip,
    const ip4_addr_t *netmask, const ip4_addr_t *gateway,
    netif_input_fn input)
{
    if (netif == NULL || device == NULL || controller_config == NULL ||
        ip == NULL || netmask == NULL || gateway == NULL || input == NULL) {
        return ERR_ARG;
    }
    device->initialized = false;
    device->netif = NULL;
    device->controller_config = *controller_config;
    device->io_mutex = xSemaphoreCreateMutex();
    if (device->io_mutex == NULL) {
        return ERR_MEM;
    }

    if (netif_add(netif, ip, netmask, gateway, device, netif_init, input) ==
        NULL) {
        vSemaphoreDelete(device->io_mutex);
        device->io_mutex = NULL;
        return ERR_IF;
    }
    return ERR_OK;
}

err_t lwip_enc28j60_poll(lwip_enc28j60_t *device, size_t packet_budget,
                         size_t *packets_processed)
{
    if (packets_processed != NULL) {
        *packets_processed = 0u;
    }
    if (device == NULL || !device->initialized || device->netif == NULL ||
        packets_processed == NULL) {
        return ERR_ARG;
    }

    for (size_t count = 0u; count < packet_budget; ++count) {
        size_t frame_length = 0u;
        if (xSemaphoreTake(device->io_mutex, portMAX_DELAY) != pdTRUE) {
            return ERR_IF;
        }
        const enc28j60_receive_result_t receive_result =
            enc28j60_receive_frame(&device->controller, device->rx_frame,
                                   sizeof(device->rx_frame), &frame_length);
        struct pbuf *packet = NULL;
        err_t allocation_result = ERR_OK;
        if (receive_result == ENC28J60_RECEIVE_FRAME) {
            packet = pbuf_alloc(PBUF_RAW, (u16_t)frame_length, PBUF_POOL);
            if (packet == NULL) {
                allocation_result = ERR_MEM;
            } else {
                allocation_result = pbuf_take(packet, device->rx_frame,
                                              (u16_t)frame_length);
            }
        }
        (void)xSemaphoreGive(device->io_mutex);

        if (receive_result == ENC28J60_RECEIVE_NO_PACKET) {
            break;
        }
        if (receive_result != ENC28J60_RECEIVE_FRAME) {
            return receive_result == ENC28J60_RECEIVE_BUFFER_TOO_SMALL
                ? ERR_BUF : ERR_IF;
        }
        if (allocation_result != ERR_OK) {
            if (packet != NULL) {
                pbuf_free(packet);
            }
            return allocation_result;
        }

        const err_t input_result = device->netif->input(packet, device->netif);
        if (input_result != ERR_OK) {
            pbuf_free(packet);
            return input_result;
        }
        ++*packets_processed;
    }
    return ERR_OK;
}

err_t lwip_enc28j60_remove(lwip_enc28j60_t *device)
{
    if (device == NULL || !device->initialized || device->netif == NULL ||
        device->io_mutex == NULL) {
        return ERR_ARG;
    }

    struct netif *netif = device->netif;
    netif_set_down(netif);
    netif_set_link_down(netif);
    netif_remove(netif);

    if (xSemaphoreTake(device->io_mutex, portMAX_DELAY) != pdTRUE) {
        return ERR_IF;
    }
    const bool deinitialized = enc28j60_deinit(&device->controller);
    (void)xSemaphoreGive(device->io_mutex);
    if (!deinitialized) {
        return ERR_IF;
    }

    device->initialized = false;
    device->netif = NULL;
    vSemaphoreDelete(device->io_mutex);
    device->io_mutex = NULL;
    return ERR_OK;
}

#endif
