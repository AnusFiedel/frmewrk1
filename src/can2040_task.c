#include "frmewrk/can2040_task.h"

#ifdef __CAN2040__

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

#include <string.h>

static can2040_device_t *reserved_devices[2];
static can2040_device_t *volatile active_devices[2];
static bool irq_handlers_installed[2];

static void can2040_event_from_irq(struct can2040 *driver, uint32_t notify,
                                   struct can2040_msg *message)
{
    can2040_device_t *device = NULL;
    for (uint8_t index = 0u; index < 2u; ++index) {
        if (reserved_devices[index] != NULL &&
            &reserved_devices[index]->driver == driver) {
            device = reserved_devices[index];
            break;
        }
    }
    if (device == NULL) {
        return;
    }

    can2040_task_event_t event = {0};
    if ((notify & CAN2040_NOTIFY_ERROR) != 0u) {
        event.type = CAN2040_EVENT_ERROR;
    } else if (notify == CAN2040_NOTIFY_RX) {
        event.type = CAN2040_EVENT_RX;
    } else if (notify == CAN2040_NOTIFY_TX) {
        event.type = CAN2040_EVENT_TX;
    } else {
        return;
    }
    if (message != NULL) {
        event.message = *message;
    }

    const uint32_t write_index = device->event_write_index;
    const uint32_t read_index = device->event_read_index;
    if ((uint32_t)(write_index - read_index) >=
        APP_CAN2040_EVENT_QUEUE_SIZE) {
        ++device->dropped_events;
        return;
    }

    device->events[write_index & (APP_CAN2040_EVENT_QUEUE_SIZE - 1u)] = event;
    __dmb();
    device->event_write_index = write_index + 1u;
}

static void can2040_pio0_irq_handler(void)
{
    can2040_device_t *device = active_devices[0];
    if (device != NULL) {
        can2040_pio_irq_handler(&device->driver);
    }
}

static void can2040_pio1_irq_handler(void)
{
    can2040_device_t *device = active_devices[1];
    if (device != NULL) {
        can2040_pio_irq_handler(&device->driver);
    }
}

static uint pio_irq_number(uint8_t pio_index)
{
    return pio_index == 0u ? PIO0_IRQ_0 : PIO1_IRQ_0;
}

static void stop_driver(can2040_device_t *device)
{
    const uint8_t pio_index = device->pio_index;
    irq_set_enabled(pio_irq_number(pio_index), false);
    can2040_stop(&device->driver);
    active_devices[pio_index] = NULL;
    device->started = false;
}

static bool pop_event(can2040_device_t *device, can2040_task_event_t *event)
{
    const uint32_t read_index = device->event_read_index;
    if (read_index == device->event_write_index) {
        return false;
    }

    __dmb();
    *event = device->events[read_index & (APP_CAN2040_EVENT_QUEUE_SIZE - 1u)];
    __dmb();
    device->event_read_index = read_index + 1u;
    return true;
}

static void can2040_task(void *argument)
{
    can2040_device_t *device = argument;
    while (!device->stop_requested) {
        can2040_task_event_t event;
        if (pop_event(device, &event)) {
            device->callback(device->callback_context, event.type,
                             &event.message);
        } else {
            vTaskDelay(pdMS_TO_TICKS(1u));
        }
    }

    stop_driver(device);
    device->task_handle = NULL;
    vTaskDelete(NULL);
}

bool can2040_device_init(can2040_device_t *device, uint8_t pio_index,
                         uint8_t gpio_rx_pin, uint8_t gpio_tx_pin,
                         uint32_t bitrate)
{
    if (device == NULL || pio_index > 1u ||
        gpio_rx_pin >= NUM_BANK0_GPIOS ||
        gpio_tx_pin >= NUM_BANK0_GPIOS || gpio_rx_pin == gpio_tx_pin ||
        bitrate < 10000u || bitrate > 1000000u ||
        reserved_devices[pio_index] != NULL) {
        return false;
    }

    *device = (can2040_device_t) {
        .bitrate = bitrate,
        .pio_index = pio_index,
        .gpio_rx_pin = gpio_rx_pin,
        .gpio_tx_pin = gpio_tx_pin,
        .initialized = true
    };
    reserved_devices[pio_index] = device;
    return true;
}

bool can2040_device_start_task(can2040_device_t *device,
                               uint16_t stack_depth_words,
                               UBaseType_t priority,
                               can2040_event_callback_t callback,
                               void *callback_context)
{
    if (device == NULL || !device->initialized || device->pio_index > 1u ||
        device->started ||
        device->task_handle != NULL || stack_depth_words == 0u ||
        callback == NULL || reserved_devices[device->pio_index] != device) {
        return false;
    }

    device->callback = callback;
    device->callback_context = callback_context;
    device->event_write_index = 0u;
    device->event_read_index = 0u;
    device->stop_requested = false;

    can2040_setup(&device->driver, device->pio_index);
    can2040_callback_config(&device->driver, can2040_event_from_irq);
    if (!irq_handlers_installed[device->pio_index]) {
        irq_set_exclusive_handler(
            pio_irq_number(device->pio_index),
            device->pio_index == 0u ? can2040_pio0_irq_handler
                                    : can2040_pio1_irq_handler);
        irq_set_priority(pio_irq_number(device->pio_index), 1u);
        irq_handlers_installed[device->pio_index] = true;
    }

    active_devices[device->pio_index] = device;
    device->started = true;
    irq_set_enabled(pio_irq_number(device->pio_index), true);
    can2040_start(&device->driver, clock_get_hz(clk_sys), device->bitrate,
                  device->gpio_rx_pin, device->gpio_tx_pin);

    device->task_handle = NULL;
    if (xTaskCreate(can2040_task, "can2040", stack_depth_words, device,
                    priority, &device->task_handle) != pdPASS) {
        stop_driver(device);
        device->callback = NULL;
        device->callback_context = NULL;
        return false;
    }
    return true;
}

int can2040_device_send(can2040_device_t *device,
                        const struct can2040_msg *message)
{
    if (device == NULL || !device->started || message == NULL ||
        message->dlc > 8u) {
        return -1;
    }

    const uint32_t id = message->id &
        ~(uint32_t)(CAN2040_ID_RTR | CAN2040_ID_EFF);
    const bool extended = (message->id & CAN2040_ID_EFF) != 0u;
    if ((!extended && id > 0x7ffu) ||
        (extended && id > 0x1fffffffu)) {
        return -1;
    }

    struct can2040_msg copy = *message;
    return can2040_transmit(&device->driver, &copy);
}

bool can2040_device_stop_task(can2040_device_t *device)
{
    if (device == NULL || device->task_handle == NULL) {
        return false;
    }
    device->stop_requested = true;
    return true;
}

bool can2040_device_deinit(can2040_device_t *device)
{
    if (device == NULL || !device->initialized ||
        device->task_handle != NULL || device->started) {
        return false;
    }

    const uint8_t pio_index = device->pio_index;
    if (reserved_devices[pio_index] != device) {
        return false;
    }
    reserved_devices[pio_index] = NULL;
    memset(device, 0, sizeof(*device));
    return true;
}

bool can2040_device_get_statistics(can2040_device_t *device,
                                   struct can2040_stats *statistics,
                                   uint32_t *dropped_events)
{
    if (device == NULL || !device->initialized || statistics == NULL) {
        return false;
    }
    can2040_get_statistics(&device->driver, statistics);
    if (dropped_events != NULL) {
        *dropped_events = device->dropped_events;
    }
    return true;
}

#endif
