#include "frmewrk/config.h"
#include "frmewrk/frame_rx_task.h"

#include "FreeRTOS.h"
#include "hardware/uart.h"
#include "pico/stdlib.h"
#include "task.h"

#ifdef __BRIDGE_UART__
#include "frmewrk/uart_bridge.h"

static uart_bridge_t app_uart_bridge;
static uint8_t app_uart_bridge_0_to_1[APP_BRIDGE_UART_BUFFER_SIZE];
static uint8_t app_uart_bridge_1_to_0[APP_BRIDGE_UART_BUFFER_SIZE];
#elif defined(__BRIDGE_i2C__)
#include "frmewrk/uart_i2c_bridge.h"

static uart_i2c_bridge_t app_uart_i2c_bridge;
#elif defined(__BRIDGE_SPI__)
#include "frmewrk/uart_spi_bridge.h"

static uart_spi_bridge_t app_uart_spi_bridge;
#endif

int main(void)
{
    stdio_init_all();
#ifdef __BRIDGE_UART__
    if (!uart_bridge_init(
            &app_uart_bridge, APP_BRIDGE_UART_BAUD_RATE,
            APP_BRIDGE_UART0_TX_PIN, APP_BRIDGE_UART0_RX_PIN,
            APP_BRIDGE_UART1_TX_PIN, APP_BRIDGE_UART1_RX_PIN,
            app_uart_bridge_0_to_1, app_uart_bridge_1_to_0,
            APP_BRIDGE_UART_BUFFER_SIZE) ||
        !uart_bridge_start_task(&app_uart_bridge,
                                APP_BRIDGE_UART_TASK_STACK_SIZE,
                                APP_BRIDGE_UART_TASK_PRIORITY)) {
        return 1;
    }
#elif defined(__BRIDGE_i2C__)
    uart_inst_t *bridge_uart =
        APP_BRIDGE_I2C_UART_INDEX == 0u ? uart0 : uart1;
    i2c_inst_t *bridge_i2c =
        APP_BRIDGE_I2C_INDEX == 0u ? i2c0 : i2c1;
    if (!uart_i2c_bridge_init(
            &app_uart_i2c_bridge, bridge_uart,
            APP_BRIDGE_I2C_UART_TX_PIN, APP_BRIDGE_I2C_UART_RX_PIN,
            APP_BRIDGE_I2C_UART_BAUD_RATE, bridge_i2c,
            APP_BRIDGE_I2C_SDA_PIN, APP_BRIDGE_I2C_SCL_PIN,
            APP_BRIDGE_I2C_BAUD_RATE, APP_BRIDGE_I2C_TIMEOUT_US,
            APP_BRIDGE_I2C_QUEUE_LENGTH) ||
        !uart_i2c_bridge_start_task(
            &app_uart_i2c_bridge, APP_BRIDGE_I2C_TASK_STACK_SIZE,
            APP_BRIDGE_I2C_TASK_PRIORITY)) {
        return 1;
    }
#elif defined(__BRIDGE_SPI__)
    uart_inst_t *bridge_uart =
        APP_BRIDGE_SPI_UART_INDEX == 0u ? uart0 : uart1;
    spi_inst_t *bridge_spi =
        APP_BRIDGE_SPI_INDEX == 0u ? spi0 : spi1;
    if (!uart_spi_bridge_init(
            &app_uart_spi_bridge, bridge_uart,
            APP_BRIDGE_SPI_UART_TX_PIN, APP_BRIDGE_SPI_UART_RX_PIN,
            APP_BRIDGE_SPI_UART_BAUD_RATE, bridge_spi,
            APP_BRIDGE_SPI_MISO_PIN, APP_BRIDGE_SPI_SCK_PIN,
            APP_BRIDGE_SPI_MOSI_PIN, APP_BRIDGE_SPI_CS_PIN,
            APP_BRIDGE_SPI_BAUD_RATE,
            APP_BRIDGE_SPI_CPOL == 0u ? SPI_CPOL_0 : SPI_CPOL_1,
            APP_BRIDGE_SPI_CPHA == 0u ? SPI_CPHA_0 : SPI_CPHA_1,
            APP_BRIDGE_SPI_CS_ACTIVE_LOW != 0u,
            APP_BRIDGE_SPI_CS_SETUP_US, APP_BRIDGE_SPI_CS_HOLD_US,
            APP_BRIDGE_SPI_QUEUE_LENGTH) ||
        !uart_spi_bridge_start_task(
            &app_uart_spi_bridge, APP_BRIDGE_SPI_TASK_STACK_SIZE,
            APP_BRIDGE_SPI_TASK_PRIORITY)) {
        return 1;
    }
#else
    uart_init(uart0, APP_UART_BAUD_RATE);
    gpio_set_function(0u, GPIO_FUNC_UART);
    gpio_set_function(1u, GPIO_FUNC_UART);
    uart_set_format(uart0, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart0, true);

    if (xTaskCreate(frame_rx_task, "frame-rx",
                    APP_FRAME_RX_TASK_STACK_SIZE, NULL,
                    APP_FRAME_RX_TASK_PRIORITY, NULL) != pdPASS) {
        return 1;
    }
#endif
    vTaskStartScheduler();

    for (;;) {
        tight_loop_contents();
    }
}
