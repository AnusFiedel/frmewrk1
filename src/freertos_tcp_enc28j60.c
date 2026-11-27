#include "frmewrk/freertos_tcp_enc28j60.h"

#ifdef __FRTCP_ENC28J60__

#include "FreeRTOS_IP.h"
#include "FreeRTOS_IP_Private.h"
#include "NetworkBufferManagement.h"
#include "semphr.h"

#include <string.h>

typedef struct {
    enc28j60_config_t controller_config;
    enc28j60_t controller;
    SemaphoreHandle_t io_mutex;
    uint8_t rx_frame[ENC28J60_MAX_FRAME_SIZE];
    bool configured;
    bool initialized;
} freertos_tcp_enc28j60_state_t;

static freertos_tcp_enc28j60_state_t state;

BaseType_t freertos_tcp_enc28j60_configure(
    const enc28j60_config_t *controller_config)
{
    if (controller_config == NULL || state.configured ||
        state.initialized) {
        return pdFAIL;
    }

    state.controller_config = *controller_config;
    state.io_mutex = xSemaphoreCreateMutex();
    if (state.io_mutex == NULL) {
        return pdFAIL;
    }
    state.configured = true;
    return pdPASS;
}

BaseType_t xNetworkInterfaceInitialise(void)
{
    if (!state.configured || state.io_mutex == NULL) {
        return pdFAIL;
    }
    if (state.initialized) {
        return pdPASS;
    }

    if (xSemaphoreTake(state.io_mutex, portMAX_DELAY) != pdTRUE) {
        return pdFAIL;
    }
    const bool initialized =
        enc28j60_init(&state.controller, &state.controller_config);
    (void)xSemaphoreGive(state.io_mutex);
    if (!initialized) {
        return pdFAIL;
    }
    state.initialized = true;
    return pdPASS;
}

BaseType_t xNetworkInterfaceOutput(
    NetworkBufferDescriptor_t *const network_buffer,
    BaseType_t release_after_send)
{
    if (network_buffer == NULL || !state.initialized ||
        network_buffer->xDataLength == 0u ||
        network_buffer->xDataLength > ENC28J60_MAX_FRAME_SIZE) {
        if (network_buffer != NULL && release_after_send != pdFALSE) {
            vReleaseNetworkBufferAndDescriptor(network_buffer);
        }
        return pdFAIL;
    }

    if (xSemaphoreTake(state.io_mutex, portMAX_DELAY) != pdTRUE) {
        if (release_after_send != pdFALSE) {
            vReleaseNetworkBufferAndDescriptor(network_buffer);
        }
        return pdFAIL;
    }
    const bool sent = enc28j60_send_frame(
        &state.controller, network_buffer->pucEthernetBuffer,
        network_buffer->xDataLength);
    (void)xSemaphoreGive(state.io_mutex);

    if (release_after_send != pdFALSE) {
        vReleaseNetworkBufferAndDescriptor(network_buffer);
    }
    return sent ? pdPASS : pdFAIL;
}

BaseType_t freertos_tcp_enc28j60_poll(size_t packet_budget,
                                      size_t *packets_processed)
{
    if (packets_processed != NULL) {
        *packets_processed = 0u;
    }
    if (packets_processed == NULL || !state.initialized ||
        state.io_mutex == NULL) {
        return pdFAIL;
    }

    for (size_t count = 0u; count < packet_budget; ++count) {
        size_t frame_length = 0u;
        if (xSemaphoreTake(state.io_mutex, portMAX_DELAY) != pdTRUE) {
            return pdFAIL;
        }
        const enc28j60_receive_result_t receive_result =
            enc28j60_receive_frame(&state.controller, state.rx_frame,
                                   sizeof(state.rx_frame), &frame_length);
        NetworkBufferDescriptor_t *network_buffer = NULL;
        if (receive_result == ENC28J60_RECEIVE_FRAME) {
            network_buffer = pxGetNetworkBufferWithDescriptor(
                frame_length, 0u);
            if (network_buffer != NULL) {
                memcpy(network_buffer->pucEthernetBuffer, state.rx_frame,
                       frame_length);
                network_buffer->xDataLength = frame_length;
            }
        }
        (void)xSemaphoreGive(state.io_mutex);

        if (receive_result == ENC28J60_RECEIVE_NO_PACKET) {
            break;
        }
        if (receive_result != ENC28J60_RECEIVE_FRAME) {
            return pdFAIL;
        }
        if (network_buffer == NULL) {
            return pdFAIL;
        }

        IPStackEvent_t receive_event = {
            .eEventType = eNetworkRxEvent,
            .pvData = network_buffer,
        };
        if (xSendEventStructToIPTask(&receive_event, 0u) != pdPASS) {
            vReleaseNetworkBufferAndDescriptor(network_buffer);
            return pdFAIL;
        }
        ++*packets_processed;
    }
    return pdPASS;
}

BaseType_t freertos_tcp_enc28j60_deinit(void)
{
    if (!state.configured || !state.initialized || state.io_mutex == NULL) {
        return pdFAIL;
    }
    if (xSemaphoreTake(state.io_mutex, portMAX_DELAY) != pdTRUE) {
        return pdFAIL;
    }
    const bool deinitialized = enc28j60_deinit(&state.controller);
    (void)xSemaphoreGive(state.io_mutex);
    if (!deinitialized) {
        return pdFAIL;
    }

    state.initialized = false;
    state.configured = false;
    vSemaphoreDelete(state.io_mutex);
    state.io_mutex = NULL;
    return pdPASS;
}

#endif
