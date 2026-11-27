#include "frmewrk/cc2531_znp.h"

#ifdef __CC2531__

#include "hardware/irq.h"

#include <stddef.h>

static cc2531_znp_t *volatile active_device;
static bool irq_handler_installed;

static bool uart_pins_valid(uart_inst_t *uart, uint8_t tx_pin,
                            uint8_t rx_pin)
{
    static const uint8_t uart0_tx[] = {0u, 12u, 16u, 28u};
    static const uint8_t uart0_rx[] = {1u, 13u, 17u, 29u};
    static const uint8_t uart1_tx[] = {4u, 8u, 20u, 24u};
    static const uint8_t uart1_rx[] = {5u, 9u, 21u, 25u};
    const uint8_t *tx_pins;
    const uint8_t *rx_pins;
    if (uart == uart0) {
        tx_pins = uart0_tx;
        rx_pins = uart0_rx;
    } else if (uart == uart1) {
        tx_pins = uart1_tx;
        rx_pins = uart1_rx;
    } else {
        return false;
    }

    bool tx_valid = false;
    bool rx_valid = false;
    for (size_t index = 0u; index < 4u; ++index) {
        tx_valid = tx_valid || tx_pin == tx_pins[index];
        rx_valid = rx_valid || rx_pin == rx_pins[index];
    }
    return tx_valid && rx_valid && tx_pin != rx_pin;
}

static uint irq_number(const cc2531_znp_t *device)
{
    return device->uart == uart0 ? UART0_IRQ : UART1_IRQ;
}

static void uart_rx_irq_handler(void)
{
    cc2531_znp_t *device = active_device;
    if (device == NULL) {
        return;
    }

    uint8_t bytes[16];
    BaseType_t higher_priority_task_woken = pdFALSE;
    while (uart_is_readable(device->uart)) {
        size_t count = 0u;
        while (count < sizeof(bytes) && uart_is_readable(device->uart)) {
            bytes[count++] = (uint8_t)uart_getc(device->uart);
        }
        const size_t sent = xStreamBufferSendFromISR(
            device->rx_stream, bytes, count, &higher_priority_task_woken);
        device->dropped_uart_bytes += (uint32_t)(count - sent);
    }
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

bool cc2531_znp_init(cc2531_znp_t *device, uart_inst_t *uart,
                     uint8_t tx_pin, uint8_t rx_pin, uint32_t baud_rate,
                     uint16_t rx_buffer_size)
{
    if (device == NULL || baud_rate == 0u || rx_buffer_size < 32u ||
        !uart_pins_valid(uart, tx_pin, rx_pin)) {
        return false;
    }

    *device = (cc2531_znp_t) {
        .uart = uart,
        .baud_rate = baud_rate,
        .tx_pin = tx_pin,
        .rx_pin = rx_pin,
        .rx_buffer_size = rx_buffer_size
    };
    device->rx_stream = xStreamBufferCreate(rx_buffer_size, 1u);
    if (device->rx_stream == NULL) {
        return false;
    }
    device->tx_mutex = xSemaphoreCreateMutex();
    if (device->tx_mutex == NULL) {
        vStreamBufferDelete(device->rx_stream);
        device->rx_stream = NULL;
        return false;
    }
    if (uart_init(uart, baud_rate) == 0u) {
        vSemaphoreDelete(device->tx_mutex);
        vStreamBufferDelete(device->rx_stream);
        device->tx_mutex = NULL;
        device->rx_stream = NULL;
        return false;
    }
    uart_set_pin(uart, tx_pin, rx_pin,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_set_format(uart, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart, true);
    device->initialized = true;
    return true;
}

static void cc2531_znp_task(void *argument)
{
    cc2531_znp_t *device = argument;
    const uint irq = irq_number(device);
    if (device->stop_requested) {
        device->task_handle = NULL;
        active_device = NULL;
        vTaskDelete(NULL);
        return;
    }

    if (!irq_handler_installed) {
        irq_add_shared_handler(irq, uart_rx_irq_handler,
                               PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_handler_installed = true;
    }
    uart_set_irq_enables(device->uart, true, false);
    irq_set_enabled(irq, true);

    uint8_t bytes[32];
    for (;;) {
        const size_t count = xStreamBufferReceive(
            device->rx_stream, bytes, sizeof(bytes), pdMS_TO_TICKS(20u));
        for (size_t index = 0u; index < count; ++index) {
            cc2531_znp_frame_t frame;
            const cc2531_znp_parse_status_t status =
                cc2531_znp_parser_feed(&device->parser, bytes[index], &frame);
            if (status == CC2531_ZNP_FRAME_READY) {
                device->callback(device->callback_context, &frame);
            } else if (status == CC2531_ZNP_FRAME_INVALID) {
                ++device->malformed_frames;
            }
        }
        if (device->stop_requested &&
            xStreamBufferBytesAvailable(device->rx_stream) == 0u) {
            break;
        }
    }

    uart_set_irq_enables(device->uart, false, false);
    irq_remove_handler(irq, uart_rx_irq_handler);
    irq_handler_installed = false;
    device->task_handle = NULL;
    active_device = NULL;
    vTaskDelete(NULL);
}

bool cc2531_znp_start_task(cc2531_znp_t *device,
                           uint16_t stack_depth_words, UBaseType_t priority,
                           cc2531_znp_frame_callback_t callback,
                           void *callback_context)
{
    if (device == NULL || !device->initialized ||
        device->task_handle != NULL || active_device != NULL ||
        stack_depth_words == 0u || callback == NULL) {
        return false;
    }

    device->callback = callback;
    device->callback_context = callback_context;
    device->stop_requested = false;
    active_device = device;
    if (xTaskCreate(cc2531_znp_task, "cc2531-znp", stack_depth_words,
                    device, priority, &device->task_handle) != pdPASS) {
        device->task_handle = NULL;
        active_device = NULL;
        return false;
    }
    return true;
}

bool cc2531_znp_send_command(cc2531_znp_t *device, uint8_t cmd0,
                             uint8_t cmd1, const uint8_t *data,
                             uint8_t data_length)
{
    uint8_t frame[CC2531_ZNP_MAX_FRAME_LENGTH];
    if (device == NULL || !device->initialized ||
        data_length > CC2531_ZNP_MAX_DATA_LENGTH ||
        (data_length != 0u && data == NULL) ||
        xSemaphoreTake(device->tx_mutex, portMAX_DELAY) != pdTRUE) {
        return false;
    }

    const size_t frame_length = cc2531_znp_encode(
        cmd0, cmd1, data, data_length, frame, sizeof(frame));
    if (frame_length == 0u) {
        (void)xSemaphoreGive(device->tx_mutex);
        return false;
    }
    uart_write_blocking(device->uart, frame, frame_length);
    (void)xSemaphoreGive(device->tx_mutex);
    return true;
}

bool cc2531_znp_stop_task(cc2531_znp_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }
    if (device->task_handle == NULL) {
        return true;
    }
    uart_set_irq_enables(device->uart, false, false);
    device->stop_requested = true;
    return true;
}

bool cc2531_znp_deinit(cc2531_znp_t *device)
{
    if (device == NULL || !device->initialized ||
        device->task_handle != NULL) {
        return false;
    }
    uart_deinit(device->uart);
    vSemaphoreDelete(device->tx_mutex);
    vStreamBufferDelete(device->rx_stream);
    device->tx_mutex = NULL;
    device->rx_stream = NULL;
    device->initialized = false;
    return true;
}

bool cc2531_znp_get_stats(const cc2531_znp_t *device,
                          uint32_t *dropped_uart_bytes,
                          uint32_t *malformed_frames)
{
    if (device == NULL || dropped_uart_bytes == NULL ||
        malformed_frames == NULL) {
        return false;
    }
    *dropped_uart_bytes = device->dropped_uart_bytes;
    *malformed_frames = device->malformed_frames;
    return true;
}

#endif
