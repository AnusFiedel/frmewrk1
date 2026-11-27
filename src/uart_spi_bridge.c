#include "frmewrk/uart_spi_bridge.h"

#ifdef __BRIDGE_SPI__

#include "FreeRTOS.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/stdlib.h"

#include <stddef.h>

#define UART_SPI_REQUEST_HEADER_SIZE 3u
#define UART_SPI_RESPONSE_HEADER_SIZE 3u
#define UART_SPI_STATUS_OK 0u
#define UART_SPI_STATUS_INVALID 1u
#define UART_SPI_STATUS_TRANSFER_ERROR 2u
#define UART_SPI_STATUS_UNSUPPORTED 3u
#define UART_SPI_BRIDGE_OP_TRANSFER 0x01u

static uart_spi_bridge_t *volatile active_bridge;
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

static bool spi_pins_valid(spi_inst_t *spi, uint8_t miso_pin,
                           uint8_t sck_pin, uint8_t mosi_pin)
{
    static const uint8_t spi0_miso[] = {0u, 4u, 16u, 20u};
    static const uint8_t spi0_sck[] = {2u, 6u, 18u, 22u};
    static const uint8_t spi0_mosi[] = {3u, 7u, 19u, 23u};
    static const uint8_t spi1_miso[] = {8u, 12u, 24u, 28u};
    static const uint8_t spi1_sck[] = {10u, 14u, 26u};
    static const uint8_t spi1_mosi[] = {11u, 15u, 27u};
    const uint8_t *miso_pins;
    const uint8_t *sck_pins;
    const uint8_t *mosi_pins;
    size_t pin_count;

    if (spi == spi0) {
        miso_pins = spi0_miso;
        sck_pins = spi0_sck;
        mosi_pins = spi0_mosi;
        pin_count = 4u;
    } else if (spi == spi1) {
        miso_pins = spi1_miso;
        sck_pins = spi1_sck;
        mosi_pins = spi1_mosi;
        pin_count = 3u;
    } else {
        return false;
    }

    bool miso_valid = false;
    bool sck_valid = false;
    bool mosi_valid = false;
    for (size_t index = 0u; index < pin_count; ++index) {
        miso_valid = miso_valid || miso_pin == miso_pins[index];
        sck_valid = sck_valid || sck_pin == sck_pins[index];
        mosi_valid = mosi_valid || mosi_pin == mosi_pins[index];
    }
    return miso_valid && sck_valid && mosi_valid &&
        miso_pin != sck_pin && miso_pin != mosi_pin && sck_pin != mosi_pin;
}

static uint irq_number(const uart_spi_bridge_t *bridge)
{
    return bridge->uart == uart0 ? UART0_IRQ : UART1_IRQ;
}

static void uart_rx_irq_handler(void)
{
    uart_spi_bridge_t *bridge = active_bridge;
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

bool uart_spi_bridge_init(uart_spi_bridge_t *bridge,
                          uart_inst_t *uart, uint8_t uart_tx_pin,
                          uint8_t uart_rx_pin, uint32_t uart_baud_rate,
                          spi_inst_t *spi, uint8_t miso_pin,
                          uint8_t sck_pin, uint8_t mosi_pin,
                          uint8_t cs_pin, uint32_t spi_baud_rate,
                          spi_cpol_t cpol, spi_cpha_t cpha,
                          bool cs_active_low, uint16_t cs_setup_us,
                          uint16_t cs_hold_us, uint8_t queue_length)
{
    if (bridge == NULL || uart_baud_rate == 0u || spi_baud_rate == 0u ||
        queue_length == 0u || !gpio_is_valid(cs_pin) ||
        !uart_pins_valid(uart, uart_tx_pin, uart_rx_pin) ||
        !spi_pins_valid(spi, miso_pin, sck_pin, mosi_pin) ||
        uart_tx_pin == cs_pin || uart_rx_pin == cs_pin ||
        uart_tx_pin == miso_pin || uart_tx_pin == sck_pin ||
        uart_tx_pin == mosi_pin || uart_rx_pin == miso_pin ||
        uart_rx_pin == sck_pin || uart_rx_pin == mosi_pin ||
        cs_pin == miso_pin || cs_pin == sck_pin || cs_pin == mosi_pin ||
        (cpol != SPI_CPOL_0 && cpol != SPI_CPOL_1) ||
        (cpha != SPI_CPHA_0 && cpha != SPI_CPHA_1)) {
        return false;
    }

    *bridge = (uart_spi_bridge_t) {
        .uart = uart,
        .spi = spi,
        .uart_baud_rate = uart_baud_rate,
        .spi_baud_rate = spi_baud_rate,
        .uart_rx_pin = uart_rx_pin,
        .uart_tx_pin = uart_tx_pin,
        .spi_miso_pin = miso_pin,
        .spi_sck_pin = sck_pin,
        .spi_mosi_pin = mosi_pin,
        .spi_cs_pin = cs_pin,
        .queue_length = queue_length,
        .cs_setup_us = cs_setup_us,
        .cs_hold_us = cs_hold_us,
        .cs_active_low = cs_active_low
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
    if (spi_init(spi, spi_baud_rate) == 0u) {
        uart_deinit(uart);
        vQueueDelete(bridge->request_queue);
        bridge->request_queue = NULL;
        return false;
    }
    uart_set_pin(uart, uart_tx_pin, uart_rx_pin,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_set_format(uart, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart, true);
    spi_set_format(spi, 8u, cpol, cpha, SPI_MSB_FIRST);
    gpio_set_function(miso_pin, GPIO_FUNC_SPI);
    gpio_set_function(sck_pin, GPIO_FUNC_SPI);
    gpio_set_function(mosi_pin, GPIO_FUNC_SPI);
    gpio_init(cs_pin);
    gpio_set_dir(cs_pin, GPIO_OUT);
    gpio_put(cs_pin, cs_active_low);
    bridge->initialized = true;
    return true;
}

static uint8_t process_transfer(uart_spi_bridge_t *bridge,
                                const frame_t *request,
                                uint8_t *read_length,
                                uint8_t response_data[APP_FRAME_MAX_PAYLOAD])
{
    if (request->payload_len < UART_SPI_REQUEST_HEADER_SIZE ||
        request->payload[0] != UART_SPI_BRIDGE_OP_TRANSFER) {
        return request->payload_len > 0u &&
               request->payload[0] != UART_SPI_BRIDGE_OP_TRANSFER
            ? UART_SPI_STATUS_UNSUPPORTED : UART_SPI_STATUS_INVALID;
    }

    const uint8_t write_length = request->payload[1];
    *read_length = request->payload[2];
    if (write_length > APP_FRAME_MAX_PAYLOAD - UART_SPI_REQUEST_HEADER_SIZE ||
        *read_length > APP_FRAME_MAX_PAYLOAD - UART_SPI_RESPONSE_HEADER_SIZE ||
        request->payload_len != UART_SPI_REQUEST_HEADER_SIZE + write_length ||
        (write_length == 0u && *read_length == 0u)) {
        *read_length = 0u;
        return UART_SPI_STATUS_INVALID;
    }

    const uint8_t transfer_length =
        write_length > *read_length ? write_length : *read_length;
    uint8_t transmit[APP_FRAME_MAX_PAYLOAD];
    uint8_t receive[APP_FRAME_MAX_PAYLOAD] = {0u};
    for (uint8_t index = 0u; index < write_length; ++index) {
        transmit[index] = request->payload[UART_SPI_REQUEST_HEADER_SIZE + index];
    }
    for (uint8_t index = write_length; index < transfer_length; ++index) {
        transmit[index] = 0xffu;
    }

    gpio_put(bridge->spi_cs_pin, !bridge->cs_active_low);
    if (bridge->cs_setup_us != 0u) {
        busy_wait_us_32(bridge->cs_setup_us);
    }
    const int transferred = spi_write_read_blocking(
        bridge->spi, transmit, receive, transfer_length);
    if (bridge->cs_hold_us != 0u) {
        busy_wait_us_32(bridge->cs_hold_us);
    }
    gpio_put(bridge->spi_cs_pin, bridge->cs_active_low);
    if (transferred != transfer_length) {
        ++bridge->transfer_errors;
        *read_length = 0u;
        return UART_SPI_STATUS_TRANSFER_ERROR;
    }

    for (uint8_t index = 0u; index < *read_length; ++index) {
        response_data[UART_SPI_RESPONSE_HEADER_SIZE + index] = receive[index];
    }
    return UART_SPI_STATUS_OK;
}

static bool send_response(uart_spi_bridge_t *bridge, const frame_t *request,
                          uint8_t status, uint8_t read_length,
                          const uint8_t response_data[APP_FRAME_MAX_PAYLOAD])
{
    frame_t response = {
        .dst_addr = request->src_addr,
        .src_addr = request->dst_addr,
        .seq = request->seq,
        .payload_len = (uint8_t)(UART_SPI_RESPONSE_HEADER_SIZE + read_length)
    };
    response.payload[0] = (uint8_t)(UART_SPI_BRIDGE_OP_TRANSFER | 0x80u);
    response.payload[1] = status;
    response.payload[2] = status == UART_SPI_STATUS_OK ? read_length : 0u;
    if (status == UART_SPI_STATUS_OK && read_length > 0u) {
        for (uint8_t index = 0u; index < read_length; ++index) {
            response.payload[UART_SPI_RESPONSE_HEADER_SIZE + index] =
                response_data[UART_SPI_RESPONSE_HEADER_SIZE + index];
        }
    } else if (status != UART_SPI_STATUS_OK) {
        response.payload_len = UART_SPI_RESPONSE_HEADER_SIZE;
    }

    uint8_t wire[FRAME_MAX_WIRE_SIZE];
    const size_t wire_length = frame_encode(&response, wire, sizeof(wire));
    return wire_length > 0u &&
        uart_write_blocking(bridge->uart, wire, (uint)wire_length) ==
            wire_length;
}

static void process_request(uart_spi_bridge_t *bridge,
                            const frame_t *request)
{
    uint8_t read_length = 0u;
    uint8_t response_data[APP_FRAME_MAX_PAYLOAD] = {0u};
    const uint8_t status = process_transfer(bridge, request, &read_length,
                                            response_data);
    if (!send_response(bridge, request, status, read_length, response_data)) {
        ++bridge->response_errors;
    }
}

static void uart_spi_bridge_task(void *argument)
{
    uart_spi_bridge_t *bridge = argument;
    const uint irq = bridge->uart == uart0 ? UART0_IRQ : UART1_IRQ;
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

bool uart_spi_bridge_start_task(uart_spi_bridge_t *bridge,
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
    if (xTaskCreate(uart_spi_bridge_task, "uart-spi", stack_depth_words,
                    bridge, priority, &bridge->task_handle) != pdPASS) {
        bridge->task_handle = NULL;
        active_bridge = NULL;
        return false;
    }
    return true;
}

bool uart_spi_bridge_stop_task(uart_spi_bridge_t *bridge)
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

bool uart_spi_bridge_get_stats(const uart_spi_bridge_t *bridge,
                               uint32_t *dropped_requests,
                               uint32_t *malformed_frames,
                               uint32_t *transfer_errors,
                               uint32_t *response_errors)
{
    if (bridge == NULL || dropped_requests == NULL ||
        malformed_frames == NULL || transfer_errors == NULL ||
        response_errors == NULL) {
        return false;
    }
    *dropped_requests = bridge->dropped_requests;
    *malformed_frames = bridge->malformed_frames;
    *transfer_errors = bridge->transfer_errors;
    *response_errors = bridge->response_errors;
    return true;
}

#endif
