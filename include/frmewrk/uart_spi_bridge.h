#ifndef FRMEWRK_UART_SPI_BRIDGE_H
#define FRMEWRK_UART_SPI_BRIDGE_H

#include "frmewrk/config.h"

#ifdef __BRIDGE_SPI__

#include "frmewrk/frame.h"

#include "FreeRTOS.h"
#include "hardware/spi.h"
#include "hardware/uart.h"
#include "queue.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_BRIDGE_SPI_UART_BAUD_RATE
#define APP_BRIDGE_SPI_UART_BAUD_RATE APP_UART_BAUD_RATE
#endif
#ifndef APP_BRIDGE_SPI_UART_INDEX
#define APP_BRIDGE_SPI_UART_INDEX 0u
#endif
#ifndef APP_BRIDGE_SPI_UART_TX_PIN
#define APP_BRIDGE_SPI_UART_TX_PIN 0u
#endif
#ifndef APP_BRIDGE_SPI_UART_RX_PIN
#define APP_BRIDGE_SPI_UART_RX_PIN 1u
#endif
#ifndef APP_BRIDGE_SPI_INDEX
#define APP_BRIDGE_SPI_INDEX 0u
#endif
#ifndef APP_BRIDGE_SPI_MISO_PIN
#define APP_BRIDGE_SPI_MISO_PIN 16u
#endif
#ifndef APP_BRIDGE_SPI_SCK_PIN
#define APP_BRIDGE_SPI_SCK_PIN 18u
#endif
#ifndef APP_BRIDGE_SPI_MOSI_PIN
#define APP_BRIDGE_SPI_MOSI_PIN 19u
#endif
#ifndef APP_BRIDGE_SPI_CS_PIN
#define APP_BRIDGE_SPI_CS_PIN 17u
#endif
#ifndef APP_BRIDGE_SPI_BAUD_RATE
#define APP_BRIDGE_SPI_BAUD_RATE 1000000u
#endif
#ifndef APP_BRIDGE_SPI_CPOL
#define APP_BRIDGE_SPI_CPOL 0u
#endif
#ifndef APP_BRIDGE_SPI_CPHA
#define APP_BRIDGE_SPI_CPHA 0u
#endif
#ifndef APP_BRIDGE_SPI_CS_ACTIVE_LOW
#define APP_BRIDGE_SPI_CS_ACTIVE_LOW 1u
#endif
#ifndef APP_BRIDGE_SPI_CS_SETUP_US
#define APP_BRIDGE_SPI_CS_SETUP_US 1u
#endif
#ifndef APP_BRIDGE_SPI_CS_HOLD_US
#define APP_BRIDGE_SPI_CS_HOLD_US 1u
#endif
#ifndef APP_BRIDGE_SPI_QUEUE_LENGTH
#define APP_BRIDGE_SPI_QUEUE_LENGTH 4u
#endif
#ifndef APP_BRIDGE_SPI_TASK_STACK_SIZE
#define APP_BRIDGE_SPI_TASK_STACK_SIZE 1536u
#endif
#ifndef APP_BRIDGE_SPI_TASK_PRIORITY
#define APP_BRIDGE_SPI_TASK_PRIORITY 3u
#endif

#if APP_BRIDGE_SPI_UART_INDEX > 1u
#error "APP_BRIDGE_SPI_UART_INDEX must be 0 or 1"
#endif
#if APP_BRIDGE_SPI_INDEX > 1u
#error "APP_BRIDGE_SPI_INDEX must be 0 or 1"
#endif
#if APP_BRIDGE_SPI_CPOL > 1u || APP_BRIDGE_SPI_CPHA > 1u || \
    APP_BRIDGE_SPI_CS_ACTIVE_LOW > 1u
#error "SPI polarity, phase, and chip-select polarity must be 0 or 1"
#endif

typedef struct {
    uart_inst_t *uart;
    spi_inst_t *spi;
    QueueHandle_t request_queue;
    TaskHandle_t task_handle;
    frame_parser_t parser;
    uint32_t uart_baud_rate;
    uint32_t spi_baud_rate;
    volatile uint32_t transfer_errors;
    volatile uint32_t dropped_requests;
    volatile uint32_t malformed_frames;
    volatile uint32_t response_errors;
    uint8_t uart_rx_pin;
    uint8_t uart_tx_pin;
    uint8_t spi_miso_pin;
    uint8_t spi_sck_pin;
    uint8_t spi_mosi_pin;
    uint8_t spi_cs_pin;
    uint8_t queue_length;
    uint16_t cs_setup_us;
    uint16_t cs_hold_us;
    volatile bool stop_requested;
    bool cs_active_low;
    bool initialized;
} uart_spi_bridge_t;

bool uart_spi_bridge_init(uart_spi_bridge_t *bridge,
                          uart_inst_t *uart, uint8_t uart_tx_pin,
                          uint8_t uart_rx_pin, uint32_t uart_baud_rate,
                          spi_inst_t *spi, uint8_t miso_pin,
                          uint8_t sck_pin, uint8_t mosi_pin,
                          uint8_t cs_pin, uint32_t spi_baud_rate,
                          spi_cpol_t cpol, spi_cpha_t cpha,
                          bool cs_active_low, uint16_t cs_setup_us,
                          uint16_t cs_hold_us, uint8_t queue_length);
bool uart_spi_bridge_start_task(uart_spi_bridge_t *bridge,
                                uint16_t stack_depth_words,
                                UBaseType_t priority);
bool uart_spi_bridge_stop_task(uart_spi_bridge_t *bridge);
bool uart_spi_bridge_get_stats(const uart_spi_bridge_t *bridge,
                               uint32_t *dropped_requests,
                               uint32_t *malformed_frames,
                               uint32_t *transfer_errors,
                               uint32_t *response_errors);

#endif

#endif
