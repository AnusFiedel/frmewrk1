#include "frmewrk/config.h"
#include "frmewrk/frame.h"

#include "FreeRTOS.h"
#include "bflb_device.h"
#include "bflb_mtimer.h"
#include "bflb_uart.h"
#include "board.h"
#include "task.h"

#include <stdint.h>
#include <stdio.h>

static struct bflb_device_s *uart_device;

void __attribute__((weak)) app_on_frame(const frame_t *frame)
{
    (void)frame;
}

#ifdef __MAC_L2__
void __attribute__((weak)) app_on_bus_activity(uint32_t now_ms)
{
    (void)now_ms;
}
#endif

static void frame_rx_task(void *argument)
{
    frame_parser_t parser;
    frame_t frame;
    (void)argument;

    frame_parser_init(&parser);
    for (;;) {
        while (bflb_uart_rxavailable(uart_device) != 0u) {
            const int byte = bflb_uart_getchar(uart_device);
            if (byte < 0) {
                break;
            }
#ifdef __MAC_L2__
            app_on_bus_activity((uint32_t)bflb_mtimer_get_time_ms());
#endif
            const int result =
                frame_parser_feed(&parser, (uint8_t)byte, &frame);
            if (result == 1) {
                app_on_frame(&frame);
            } else if (result < 0) {
                printf("discarded malformed frame\r\n");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1u));
    }
}

int main(void)
{
#if defined(CONFIG_COMPAT_V2) && CONFIG_COMPAT_V2
    board_init();
#endif
    board_uartx_gpio_init();
    uart_device = bflb_device_get_by_name(DEFAULT_TEST_UART);
    if (uart_device == NULL) {
        printf("BL616 UART device not found\r\n");
        for (;;) {
        }
    }

    struct bflb_uart_config_s uart_config = {
        .baudrate = APP_BL616_UART_BAUD_RATE,
        .data_bits = UART_DATA_BITS_8,
        .stop_bits = UART_STOP_BITS_1,
        .parity = UART_PARITY_NONE,
        .flow_ctrl = 0u,
        .tx_fifo_threshold = 7u,
        .rx_fifo_threshold = 7u,
        .bit_order = UART_LSB_FIRST
    };
    bflb_uart_init(uart_device, &uart_config);

    if (xTaskCreate(frame_rx_task, "frame-rx",
                    APP_BL616_RX_TASK_STACK_SIZE, NULL,
                    APP_BL616_RX_TASK_PRIORITY, NULL) != pdPASS) {
        printf("BL616 frame task creation failed\r\n");
        for (;;) {
        }
    }

    vTaskStartScheduler();
    for (;;) {
    }
}
