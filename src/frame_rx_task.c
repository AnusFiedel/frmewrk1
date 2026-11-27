#include "frmewrk/frame_rx_task.h"

#include "frmewrk/config.h"
#include "frmewrk/frame.h"

#include "FreeRTOS.h"
#include "hardware/uart.h"
#include "task.h"

#ifdef __MAC_L2__
#include "pico/time.h"
#endif

#include <stdio.h>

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

void frame_rx_task(void *argument)
{
    frame_parser_t parser;
    frame_t frame;
    (void)argument;

    frame_parser_init(&parser);
    for (;;) {
        while (uart_is_readable(uart0)) {
            const uint8_t byte = (uint8_t)uart_getc(uart0);
#ifdef __MAC_L2__
            app_on_bus_activity((uint32_t)to_ms_since_boot(get_absolute_time()));
#endif
            const int result = frame_parser_feed(&parser, byte, &frame);
            if (result == 1) {
                app_on_frame(&frame);
            } else if (result < 0) {
                printf("discarded malformed frame\n");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1u));
    }
}
