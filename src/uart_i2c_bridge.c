#include "frmewrk/uart_i2c_bridge.h"

#ifdef __BRIDGE_i2C__

#include "FreeRTOS.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"

#include <stddef.h>

#define UART_I2C_RESPONSE_HEADER_SIZE 3u
#define UART_I2C_REQUEST_HEADER_SIZE 4u
#define UART_I2C_STATUS_OK 0u
#define UART_I2C_STATUS_INVALID 1u
#define UART_I2C_STATUS_BUS_ERROR 2u
#define UART_I2C_STATUS_UNSUPPORTED 3u
#define UART_I2C_MAX_TIMEOUT_US 60000000u

static uart_i2c_bridge_t *volatile active_bridge;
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

static bool i2c_pins_valid(i2c_inst_t *i2c, uint8_t sda_pin,
                           uint8_t scl_pin)
{
    if (sda_pin == scl_pin || !gpio_is_valid(sda_pin) ||
        !gpio_is_valid(scl_pin)) {
        return false;
    }
    if (i2c == i2c0) {
        return sda_pin % 4u == 0u && scl_pin == (uint8_t)(sda_pin + 1u);
    }
    if (i2c == i2c1) {
        return sda_pin % 4u == 2u && scl_pin == (uint8_t)(sda_pin + 1u);
    }
    return false;
}

static uint irq_number(const uart_i2c_bridge_t *bridge)
{
    return bridge->uart == uart0 ? UART0_IRQ : UART1_IRQ;
}

static void uart_rx_irq_handler(void)
{
    uart_i2c_bridge_t *bridge = active_bridge;
    if (bridge == NULL) {
        return;
    }

    BaseType_t higher_priority_task_woken = pdFALSE;
    while (uart_is_readable(bridge->uart)) {
        const uint8_t byte = (uint8_t)uart_getc(bridge->uart);
        frame_t frame;
        const int result = frame_parser_feed(&bridge->parser, byte, &frame);
        if (result < 0) {
            ++bridge->malformed_frames;
        } else if (result == 1 &&
                   xQueueSendFromISR(bridge->request_queue, &frame,
                                     &higher_priority_task_woken) != pdPASS) {
            ++bridge->dropped_requests;
        }
    }
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

bool uart_i2c_bridge_init(uart_i2c_bridge_t *bridge,
                          uart_inst_t *uart, uint8_t uart_tx_pin,
                          uint8_t uart_rx_pin, uint32_t uart_baud_rate,
                          i2c_inst_t *i2c, uint8_t i2c_sda_pin,
                          uint8_t i2c_scl_pin, uint32_t i2c_baud_rate,
                          uint32_t i2c_timeout_us, uint8_t queue_length)
{
    if (bridge == NULL || uart_baud_rate == 0u || i2c_baud_rate == 0u ||
        i2c_timeout_us == 0u || i2c_timeout_us > UART_I2C_MAX_TIMEOUT_US ||
        queue_length == 0u ||
        !uart_pins_valid(uart, uart_tx_pin, uart_rx_pin) ||
        !i2c_pins_valid(i2c, i2c_sda_pin, i2c_scl_pin) ||
        uart_tx_pin == i2c_sda_pin || uart_tx_pin == i2c_scl_pin ||
        uart_rx_pin == i2c_sda_pin || uart_rx_pin == i2c_scl_pin) {
        return false;
    }

    *bridge = (uart_i2c_bridge_t) {
        .uart = uart,
        .i2c = i2c,
        .i2c_timeout_us = i2c_timeout_us,
        .uart_rx_pin = uart_rx_pin,
        .uart_tx_pin = uart_tx_pin,
        .i2c_sda_pin = i2c_sda_pin,
        .i2c_scl_pin = i2c_scl_pin,
        .uart_baud_rate = uart_baud_rate,
        .i2c_baud_rate = i2c_baud_rate,
        .queue_length = queue_length
    };
    frame_parser_init(&bridge->parser);
    bridge->request_queue = xQueueCreate(queue_length, sizeof(frame_t));
    if (bridge->request_queue == NULL) {
        return false;
    }

    if (uart_init(uart, uart_baud_rate) == 0u) {
        vQueueDelete(bridge->request_queue);
        bridge->request_queue = NULL;
        return false;
    }
    if (i2c_init(i2c, i2c_baud_rate) == 0u) {
        uart_deinit(uart);
        vQueueDelete(bridge->request_queue);
        bridge->request_queue = NULL;
        return false;
    }
    uart_set_pin(uart, uart_tx_pin, uart_rx_pin,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_set_format(uart, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart, true);
    gpio_set_function(i2c_sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(i2c_scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(i2c_sda_pin);
    gpio_pull_up(i2c_scl_pin);
    bridge->initialized = true;
    return true;
}

static bool request_is_valid(const frame_t *request, uint8_t *opcode,
                             uint8_t *write_length, uint8_t *read_length)
{
    if (request->payload_len < UART_I2C_REQUEST_HEADER_SIZE) {
        return false;
    }
    *opcode = request->payload[0];
    *write_length = request->payload[2];
    *read_length = request->payload[3];
    if (request->payload[1] > 0x7fu ||
        *write_length > APP_FRAME_MAX_PAYLOAD - UART_I2C_REQUEST_HEADER_SIZE ||
        *read_length > APP_FRAME_MAX_PAYLOAD - UART_I2C_RESPONSE_HEADER_SIZE ||
        request->payload_len != UART_I2C_REQUEST_HEADER_SIZE + *write_length) {
        return false;
    }

    switch (*opcode) {
    case UART_I2C_BRIDGE_OP_WRITE:
        return *write_length > 0u && *read_length == 0u;
    case UART_I2C_BRIDGE_OP_READ:
        return *write_length == 0u && *read_length > 0u;
    case UART_I2C_BRIDGE_OP_WRITE_READ:
        return *write_length > 0u && *read_length > 0u;
    default:
        return false;
    }
}

static uint8_t execute_i2c_request(uart_i2c_bridge_t *bridge,
                                   const frame_t *request,
                                   uint8_t write_length,
                                   uint8_t read_length,
                                   uint8_t response_data[APP_FRAME_MAX_PAYLOAD])
{
    const uint8_t address = request->payload[1];
    const uint8_t *write_data =
        &request->payload[UART_I2C_REQUEST_HEADER_SIZE];
    const absolute_time_t deadline =
        make_timeout_time_us(bridge->i2c_timeout_us);

    if (write_length > 0u) {
        const int write_result = i2c_write_blocking_until(
            bridge->i2c, address, write_data, write_length,
            read_length > 0u, deadline);
        if (write_result != write_length) {
            return UART_I2C_STATUS_BUS_ERROR;
        }
    }
    if (read_length > 0u) {
        const int read_result = i2c_read_blocking_until(
            bridge->i2c, address,
            &response_data[UART_I2C_RESPONSE_HEADER_SIZE], read_length,
            false, deadline);
        if (read_result != read_length) {
            return UART_I2C_STATUS_BUS_ERROR;
        }
    }
    return UART_I2C_STATUS_OK;
}

static bool send_response(uart_i2c_bridge_t *bridge, const frame_t *request,
                          uint8_t opcode, uint8_t status,
                          uint8_t read_length,
                          const uint8_t response_data[APP_FRAME_MAX_PAYLOAD])
{
    frame_t response = {
        .dst_addr = request->src_addr,
        .src_addr = request->dst_addr,
        .seq = request->seq,
        .payload_len = (uint8_t)(UART_I2C_RESPONSE_HEADER_SIZE + read_length)
    };
    response.payload[0] = (uint8_t)(opcode | 0x80u);
    response.payload[1] = status;
    response.payload[2] = status == UART_I2C_STATUS_OK ? read_length : 0u;
    if (status == UART_I2C_STATUS_OK && read_length > 0u) {
        for (uint8_t index = 0u; index < read_length; ++index) {
            response.payload[UART_I2C_RESPONSE_HEADER_SIZE + index] =
                response_data[UART_I2C_RESPONSE_HEADER_SIZE + index];
        }
    } else if (status != UART_I2C_STATUS_OK) {
        response.payload_len = UART_I2C_RESPONSE_HEADER_SIZE;
    }

    uint8_t wire[FRAME_MAX_WIRE_SIZE];
    const size_t wire_length = frame_encode(&response, wire, sizeof(wire));
    return wire_length > 0u &&
        uart_write_blocking(bridge->uart, wire, (uint)wire_length) ==
            wire_length;
}

static void process_request(uart_i2c_bridge_t *bridge,
                            const frame_t *request)
{
    uint8_t opcode = request->payload_len > 0u ? request->payload[0] : 0u;
    uint8_t write_length = 0u;
    uint8_t read_length = 0u;
    uint8_t response_data[APP_FRAME_MAX_PAYLOAD] = {0u};
    uint8_t status;

    if (!request_is_valid(request, &opcode, &write_length, &read_length)) {
        status = opcode >= UART_I2C_BRIDGE_OP_WRITE &&
                 opcode <= UART_I2C_BRIDGE_OP_WRITE_READ
            ? UART_I2C_STATUS_INVALID : UART_I2C_STATUS_UNSUPPORTED;
        read_length = 0u;
    } else {
        status = execute_i2c_request(bridge, request, write_length,
                                     read_length, response_data);
        if (status == UART_I2C_STATUS_BUS_ERROR) {
            ++bridge->i2c_errors;
            read_length = 0u;
        }
    }

    if (!send_response(bridge, request, opcode, status, read_length,
                       response_data)) {
        ++bridge->response_errors;
    }
}

static void uart_i2c_bridge_task(void *argument)
{
    uart_i2c_bridge_t *bridge = argument;
    const uint irq = irq_number(bridge);
    if (bridge->stop_requested) {
        bridge->task_handle = NULL;
        active_bridge = NULL;
        vTaskDelete(NULL);
        return;
    }

    if (!irq_handler_installed) {
        irq_add_shared_handler(irq, uart_rx_irq_handler,
                               PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_handler_installed = true;
    }
    uart_set_irq_enables(bridge->uart, true, false);
    irq_set_enabled(irq, true);

    for (;;) {
        frame_t request;
        if (xQueueReceive(bridge->request_queue, &request,
                          pdMS_TO_TICKS(20u)) == pdPASS) {
            process_request(bridge, &request);
        }
        if (bridge->stop_requested &&
            uxQueueMessagesWaiting(bridge->request_queue) == 0u) {
            break;
        }
    }

    uart_set_irq_enables(bridge->uart, false, false);
    irq_remove_handler(irq, uart_rx_irq_handler);
    irq_handler_installed = false;
    bridge->task_handle = NULL;
    active_bridge = NULL;
    vTaskDelete(NULL);
}

bool uart_i2c_bridge_start_task(uart_i2c_bridge_t *bridge,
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
    if (xTaskCreate(uart_i2c_bridge_task, "uart-i2c", stack_depth_words,
                    bridge, priority, &bridge->task_handle) != pdPASS) {
        bridge->task_handle = NULL;
        active_bridge = NULL;
        return false;
    }
    return true;
}

bool uart_i2c_bridge_stop_task(uart_i2c_bridge_t *bridge)
{
    if (bridge == NULL || !bridge->initialized) {
        return false;
    }
    if (bridge->task_handle == NULL) {
        return true;
    }
    uart_set_irq_enables(bridge->uart, false, false);
    bridge->stop_requested = true;
    return true;
}

bool uart_i2c_bridge_get_stats(const uart_i2c_bridge_t *bridge,
                               uint32_t *dropped_requests,
                               uint32_t *malformed_frames,
                               uint32_t *i2c_errors,
                               uint32_t *response_errors)
{
    if (bridge == NULL || dropped_requests == NULL ||
        malformed_frames == NULL || i2c_errors == NULL ||
        response_errors == NULL) {
        return false;
    }
    *dropped_requests = bridge->dropped_requests;
    *malformed_frames = bridge->malformed_frames;
    *i2c_errors = bridge->i2c_errors;
    *response_errors = bridge->response_errors;
    return true;
}

#endif
