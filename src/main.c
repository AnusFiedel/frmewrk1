#include "frmewrk/config.h"
#include "frmewrk/frame_rx_task.h"

#include "FreeRTOS.h"
#include "hardware/uart.h"
#include "pico/stdlib.h"
#include "task.h"

int main(void)
{
    stdio_init_all();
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
    vTaskStartScheduler();

    for (;;) {
        tight_loop_contents();
    }
}
