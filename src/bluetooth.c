#include "frmewrk/bluetooth.h"

#if defined(__BLUETOOTH__) || defined(__BT__)

#include "btstack.h"
#include "bluetooth_nus.h"
#include "pico/btstack_cyw43.h"
#include "pico/cyw43_arch.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include <string.h>

#define BLUETOOTH_TX_QUEUE_LENGTH 8u
#define BLUETOOTH_TASK_STACK_SIZE 2048u
#define BLUETOOTH_TASK_PRIORITY 2u
#define BLUETOOTH_TX_POLL_INTERVAL_MS 10u

/* Handles follow the fixed attribute order in bluetooth_nus.gatt. */
#define BLUETOOTH_NUS_RX_VALUE_HANDLE 0x0006u
#define BLUETOOTH_NUS_TX_VALUE_HANDLE 0x0008u
#define BLUETOOTH_NUS_TX_CCC_HANDLE 0x0009u

typedef struct {
    uint8_t length;
    uint8_t data[BLUETOOTH_NUS_MAX_PAYLOAD];
} bluetooth_tx_packet_t;

static QueueHandle_t tx_queue;
static TaskHandle_t bluetooth_task_handle;
static btstack_timer_source_t tx_timer;
static hci_event_callback_registration_t hci_event_callback_registration;
static bluetooth_nus_rx_callback_t rx_callback;
static bluetooth_state_callback_t state_callback;
static void *callback_context;
static volatile bluetooth_state_t bluetooth_state = BLUETOOTH_STATE_STOPPED;
static volatile bool connected;
static volatile bool notifications_enabled;
static bool can_send_pending;
static uint16_t connection_handle = 0xffffu;
static volatile uint32_t dropped_tx_packets;
static bool initialized;

static void set_state(bluetooth_state_t state)
{
    bluetooth_state = state;
    if (state_callback != NULL) {
        state_callback(callback_context, state);
    }
}

static void start_advertising(void)
{
    static const uint8_t flags[] = {
        0x02u, BLUETOOTH_DATA_TYPE_FLAGS, 0x06u
    };
    const char name[] = "frmewrk1";
    uint8_t advertising_data[sizeof(flags) + sizeof(name) + 1u];
    memcpy(advertising_data, flags, sizeof(flags));
    advertising_data[sizeof(flags)] = (uint8_t)(sizeof(name));
    advertising_data[sizeof(flags) + 1u] =
        BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME;
    memcpy(&advertising_data[sizeof(flags) + 2u], name, sizeof(name) - 1u);

    gap_advertisements_set_params(0x0030u, 0x0030u, 0u, 0u, NULL, 0x07u, 0u);
    gap_advertisements_set_data((uint8_t)sizeof(advertising_data),
                                advertising_data);
    gap_advertisements_enable(1u);
    set_state(BLUETOOTH_STATE_ADVERTISING);
}

static void tx_timer_handler(btstack_timer_source_t *timer)
{
    if (connected && notifications_enabled && !can_send_pending &&
        tx_queue != NULL && uxQueueMessagesWaiting(tx_queue) != 0u) {
        can_send_pending = true;
        att_server_request_can_send_now_event(connection_handle);
    }
    btstack_run_loop_set_timer(timer, BLUETOOTH_TX_POLL_INTERVAL_MS);
    btstack_run_loop_add_timer(timer);
}

static int att_write_callback(hci_con_handle_t con_handle,
                              uint16_t attribute_handle,
                              uint16_t transaction_mode, uint16_t offset,
                              uint8_t *buffer, uint16_t buffer_size)
{
    (void)con_handle;
    if (transaction_mode != ATT_TRANSACTION_MODE_NONE) {
        return ATT_ERROR_REQUEST_NOT_SUPPORTED;
    }
    if (offset != 0u) {
        return ATT_ERROR_INVALID_OFFSET;
    }

    if (attribute_handle == BLUETOOTH_NUS_RX_VALUE_HANDLE) {
        if (buffer_size > BLUETOOTH_NUS_MAX_PAYLOAD) {
            return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;
        }
        if (rx_callback != NULL) {
            rx_callback(callback_context, buffer, buffer_size);
        }
        return ATT_ERROR_SUCCESS;
    }

    if (attribute_handle == BLUETOOTH_NUS_TX_CCC_HANDLE) {
        if (buffer_size != 2u) {
            return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;
        }
        notifications_enabled =
            ((uint16_t)buffer[0] | ((uint16_t)buffer[1] << 8u)) != 0u;
        if (!notifications_enabled) {
            can_send_pending = false;
        }
        return ATT_ERROR_SUCCESS;
    }

    return ATT_ERROR_WRITE_NOT_PERMITTED;
}

static void handle_can_send_now(void)
{
    can_send_pending = false;
    if (!connected || !notifications_enabled || tx_queue == NULL) {
        return;
    }

    bluetooth_tx_packet_t tx_packet;
    if (xQueueReceive(tx_queue, &tx_packet, 0u) != pdPASS) {
        return;
    }
    const uint8_t status = att_server_notify(
        connection_handle, BLUETOOTH_NUS_TX_VALUE_HANDLE,
        tx_packet.data, tx_packet.length);
    if (status != ERROR_CODE_SUCCESS &&
        xQueueSendToFront(tx_queue, &tx_packet, 0u) != pdPASS) {
        ++dropped_tx_packets;
    }
}

static void packet_handler(uint8_t packet_type, uint16_t channel,
                           uint8_t *packet, uint16_t size)
{
    (void)channel;
    (void)size;
    if (packet_type != HCI_EVENT_PACKET) {
        return;
    }

    switch (hci_event_packet_get_type(packet)) {
    case HCI_EVENT_STATE:
        if (btstack_event_state_get_state(packet) == HCI_STATE_WORKING) {
            start_advertising();
        }
        break;
    case HCI_EVENT_META:
        if (hci_event_le_meta_get_subevent_code(packet) ==
            HCI_SUBEVENT_LE_CONNECTION_COMPLETE) {
            const uint8_t status =
                hci_subevent_le_connection_complete_get_status(packet);
            if (status == ERROR_CODE_SUCCESS) {
                connection_handle =
                    hci_subevent_le_connection_complete_get_connection_handle(
                        packet);
                connected = true;
                notifications_enabled = false;
                set_state(BLUETOOTH_STATE_CONNECTED);
            }
        }
        break;
    case HCI_EVENT_DISCONNECTION_COMPLETE:
        connection_handle = 0xffffu;
        connected = false;
        notifications_enabled = false;
        can_send_pending = false;
        while (tx_queue != NULL) {
            bluetooth_tx_packet_t discarded;
            if (xQueueReceive(tx_queue, &discarded, 0u) != pdPASS) {
                break;
            }
            ++dropped_tx_packets;
        }
        start_advertising();
        break;
    case ATT_EVENT_CAN_SEND_NOW:
        handle_can_send_now();
        break;
    default:
        break;
    }
}

static void bluetooth_task(void *argument)
{
    (void)argument;
    if (cyw43_arch_init() != 0) {
        set_state(BLUETOOTH_STATE_ERROR);
        bluetooth_task_handle = NULL;
        vTaskDelete(NULL);
        return;
    }
    btstack_cyw43_init(cyw43_arch_async_context());
    l2cap_init();
    sm_init();
    att_server_init(profile_data, NULL, att_write_callback);
    att_server_register_packet_handler(packet_handler);
    hci_event_callback_registration.callback = &packet_handler;
    hci_add_event_handler(&hci_event_callback_registration);

    btstack_run_loop_set_timer_handler(&tx_timer, tx_timer_handler);
    btstack_run_loop_set_timer(&tx_timer, BLUETOOTH_TX_POLL_INTERVAL_MS);
    btstack_run_loop_add_timer(&tx_timer);
    if (hci_power_control(HCI_POWER_ON) != ERROR_CODE_SUCCESS) {
        set_state(BLUETOOTH_STATE_ERROR);
        bluetooth_task_handle = NULL;
        vTaskDelete(NULL);
        return;
    }
    btstack_run_loop_execute();
    bluetooth_task_handle = NULL;
    vTaskDelete(NULL);
}

bool bluetooth_init(bluetooth_nus_rx_callback_t receive_callback,
                    bluetooth_state_callback_t new_state_callback,
                    void *context)
{
    if (initialized || receive_callback == NULL) {
        return false;
    }

    rx_callback = receive_callback;
    state_callback = new_state_callback;
    callback_context = context;
    tx_queue = xQueueCreate(BLUETOOTH_TX_QUEUE_LENGTH,
                            sizeof(bluetooth_tx_packet_t));
    if (tx_queue == NULL) {
        return false;
    }
    initialized = true;
    set_state(BLUETOOTH_STATE_STARTING);
    if (xTaskCreate(bluetooth_task, "bluetooth", BLUETOOTH_TASK_STACK_SIZE,
                    NULL, BLUETOOTH_TASK_PRIORITY,
                    &bluetooth_task_handle) != pdPASS) {
        vQueueDelete(tx_queue);
        tx_queue = NULL;
        bluetooth_task_handle = NULL;
        initialized = false;
        set_state(BLUETOOTH_STATE_ERROR);
        return false;
    }
    return true;
}

bool bluetooth_send(const uint8_t *data, size_t length)
{
    if (!initialized || !connected || !notifications_enabled ||
        tx_queue == NULL || data == NULL || length == 0u ||
        length > BLUETOOTH_NUS_MAX_PAYLOAD) {
        return false;
    }

    bluetooth_tx_packet_t packet = {0};
    packet.length = (uint8_t)length;
    memcpy(packet.data, data, length);
    return xQueueSend(tx_queue, &packet, 0u) == pdPASS;
}

bool bluetooth_is_connected(void)
{
    return connected;
}

bluetooth_state_t bluetooth_get_state(void)
{
    return bluetooth_state;
}

uint32_t bluetooth_get_dropped_tx_packets(void)
{
    return dropped_tx_packets;
}

#endif
