#include "frmewrk/uart_bridge.h"

#ifdef __BRIDGE_UART__

#include "FreeRTOS.h"
#include "hardware/irq.h"

#include <stddef.h>

#define UART_BRIDGE_TASK_BURST 16u

static uart_bridge_t *volatile active_bridge;
static bool irq_handlers_installed;

static bool uart_pin_pair_valid(uart_inst_t *uart, uint8_t tx_pin,
                                uint8_t rx_pin)
{
    static const uint8_t uart0_tx_pins[] = {0u, 12u, 16u, 28u};
    static const uint8_t uart0_rx_pins[] = {1u, 13u, 17u, 29u};
    static const uint8_t uart1_tx_pins[] = {4u, 8u, 20u, 24u};
    static const uint8_t uart1_rx_pins[] = {5u, 9u, 21u, 25u};
    const uint8_t *tx_pins;
    const uint8_t *rx_pins;

    if (uart == uart0) {
        tx_pins = uart0_tx_pins;
        rx_pins = uart0_rx_pins;
    } else if (uart == uart1) {
        tx_pins = uart1_tx_pins;
        rx_pins = uart1_rx_pins;
    } else {
        return false;
    }

    bool tx_valid = false;
    bool rx_valid = false;
    for (size_t index = 0u; index < 4u; ++index) {
        tx_valid = tx_valid || tx_pin == tx_pins[index];
        rx_valid = rx_valid || rx_pin == rx_pins[index];
    }
    return tx_valid && rx_valid;
}

bool uart_bridge_init(uart_bridge_t *bridge, uint32_t baud_rate,
                      uint8_t uart0_tx_pin, uint8_t uart0_rx_pin,
                      uint8_t uart1_tx_pin, uint8_t uart1_rx_pin,
                      uint8_t *buffer_0_to_1, uint8_t *buffer_1_to_0,
                      uint16_t buffer_capacity)
{
    if (bridge == NULL || baud_rate == 0u ||
        !uart_pin_pair_valid(uart0, uart0_tx_pin, uart0_rx_pin) ||
        !uart_pin_pair_valid(uart1, uart1_tx_pin, uart1_rx_pin) ||
        uart0_tx_pin == uart1_tx_pin || uart0_tx_pin == uart1_rx_pin ||
        uart0_rx_pin == uart1_tx_pin || uart0_rx_pin == uart1_rx_pin ||
        buffer_0_to_1 == NULL || buffer_1_to_0 == NULL ||
        buffer_0_to_1 == buffer_1_to_0 || buffer_capacity < 2u) {
        return false;
    }

    *bridge = (uart_bridge_t) {
        .uart0 = uart0,
        .uart1 = uart1,
        .uart0_rx_pin = uart0_rx_pin,
        .uart0_tx_pin = uart0_tx_pin,
        .uart1_rx_pin = uart1_rx_pin,
        .uart1_tx_pin = uart1_tx_pin,
        .buffer_0_to_1 = buffer_0_to_1,
        .buffer_1_to_0 = buffer_1_to_0,
        .buffer_capacity = buffer_capacity
    };

    if (uart_init(uart0, baud_rate) == 0u) {
        return false;
    }
    if (uart_init(uart1, baud_rate) == 0u) {
        uart_deinit(uart0);
        return false;
    }
    uart_set_pin(uart0, uart0_tx_pin, uart0_rx_pin,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_set_pin(uart1, uart1_tx_pin, uart1_rx_pin,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_set_format(uart0, 8u, 1u, UART_PARITY_NONE);
    uart_set_format(uart1, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart0, true);
    uart_set_fifo_enabled(uart1, true);
    bridge->initialized = true;
    return true;
}

static uint16_t next_index(uint16_t index, uint16_t capacity)
{
    ++index;
    return index == capacity ? 0u : index;
}

static bool queue_from_isr(uint8_t *buffer, uint16_t capacity,
                           volatile uint16_t *head,
                           volatile uint16_t *tail, uint8_t value)
{
    const uint16_t next = next_index(*head, capacity);
    if (next == *tail) {
        return false;
    }
    buffer[*head] = value;
    *head = next;
    return true;
}

static void capture_uart_rx(uart_bridge_t *bridge, uart_inst_t *uart,
                            bool from_uart0)
{
    uint8_t *buffer = from_uart0 ? bridge->buffer_0_to_1
                                 : bridge->buffer_1_to_0;
    volatile uint16_t *head = from_uart0 ? &bridge->head_0_to_1
                                        : &bridge->head_1_to_0;
    volatile uint16_t *tail = from_uart0 ? &bridge->tail_0_to_1
                                        : &bridge->tail_1_to_0;
    volatile uint32_t *dropped = from_uart0 ? &bridge->dropped_0_to_1
                                            : &bridge->dropped_1_to_0;
    BaseType_t higher_priority_task_woken = pdFALSE;
    bool received = false;

    while (uart_is_readable(uart)) {
        const uint8_t value = (uint8_t)uart_getc(uart);
        received = true;
        if (!queue_from_isr(buffer, bridge->buffer_capacity, head, tail,
                            value)) {
            ++(*dropped);
        }
    }

    if (received && bridge->task_handle != NULL) {
        vTaskNotifyGiveFromISR(bridge->task_handle,
                               &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}

static void uart0_irq_handler(void)
{
    uart_bridge_t *bridge = active_bridge;
    if (bridge != NULL) {
        capture_uart_rx(bridge, uart0, true);
    }
}

static void uart1_irq_handler(void)
{
    uart_bridge_t *bridge = active_bridge;
    if (bridge != NULL) {
        capture_uart_rx(bridge, uart1, false);
    }
}

static uint16_t flush_to_uart(uart_bridge_t *bridge, uart_inst_t *uart,
                              uint8_t *buffer, volatile uint16_t *head,
                              volatile uint16_t *tail)
{
    uint16_t sent = 0u;
    while (*tail != *head && sent < UART_BRIDGE_TASK_BURST) {
        const uint8_t value = buffer[*tail];
        *tail = next_index(*tail, bridge->buffer_capacity);
        uart_putc_raw(uart, value);
        ++sent;
    }
    return sent;
}

static bool has_pending_data(const uart_bridge_t *bridge)
{
    return bridge->head_0_to_1 != bridge->tail_0_to_1 ||
        bridge->head_1_to_0 != bridge->tail_1_to_0;
}

static void uart_bridge_task(void *argument)
{
    uart_bridge_t *bridge = argument;
    if (bridge->stop_requested) {
        bridge->task_handle = NULL;
        active_bridge = NULL;
        vTaskDelete(NULL);
        return;
    }

    if (!irq_handlers_installed) {
        irq_add_shared_handler(UART0_IRQ, uart0_irq_handler,
                               PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_add_shared_handler(UART1_IRQ, uart1_irq_handler,
                               PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_handlers_installed = true;
    }
    uart_set_irq_enables(bridge->uart0, true, false);
    uart_set_irq_enables(bridge->uart1, true, false);
    irq_set_enabled(UART0_IRQ, true);
    irq_set_enabled(UART1_IRQ, true);

    for (;;) {
        uint16_t sent = 0u;
        sent += flush_to_uart(bridge, bridge->uart1,
                              bridge->buffer_0_to_1,
                              &bridge->head_0_to_1, &bridge->tail_0_to_1);
        sent += flush_to_uart(bridge, bridge->uart0,
                              bridge->buffer_1_to_0,
                              &bridge->head_1_to_0, &bridge->tail_1_to_0);

        if (bridge->stop_requested && !has_pending_data(bridge)) {
            break;
        }
        if (sent == 0u) {
            (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        }
    }

    uart_set_irq_enables(bridge->uart0, false, false);
    uart_set_irq_enables(bridge->uart1, false, false);
    irq_remove_handler(UART0_IRQ, uart0_irq_handler);
    irq_remove_handler(UART1_IRQ, uart1_irq_handler);
    irq_handlers_installed = false;
    bridge->task_handle = NULL;
    active_bridge = NULL;
    vTaskDelete(NULL);
}

bool uart_bridge_start_task(uart_bridge_t *bridge,
                            uint16_t stack_depth_words,
                            UBaseType_t priority)
{
    if (bridge == NULL || !bridge->initialized ||
        bridge->task_handle != NULL || active_bridge != NULL ||
        stack_depth_words == 0u) {
        return false;
    }

    bridge->stop_requested = false;
    active_bridge = bridge;
    if (xTaskCreate(uart_bridge_task, "uart-bridge", stack_depth_words,
                    bridge, priority, &bridge->task_handle) != pdPASS) {
        bridge->task_handle = NULL;
        active_bridge = NULL;
        return false;
    }
    return true;
}

bool uart_bridge_stop_task(uart_bridge_t *bridge)
{
    if (bridge == NULL || !bridge->initialized) {
        return false;
    }
    if (bridge->task_handle == NULL) {
        return true;
    }

    uart_set_irq_enables(bridge->uart0, false, false);
    uart_set_irq_enables(bridge->uart1, false, false);
    bridge->stop_requested = true;
    xTaskNotifyGive(bridge->task_handle);
    return true;
}

bool uart_bridge_get_dropped_bytes(const uart_bridge_t *bridge,
                                   uint32_t *dropped_0_to_1,
                                   uint32_t *dropped_1_to_0)
{
    if (bridge == NULL || dropped_0_to_1 == NULL ||
        dropped_1_to_0 == NULL) {
        return false;
    }
    *dropped_0_to_1 = bridge->dropped_0_to_1;
    *dropped_1_to_0 = bridge->dropped_1_to_0;
    return true;
}

#endif
