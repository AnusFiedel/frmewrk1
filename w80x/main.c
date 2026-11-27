#include "frmewrk/config.h"
#include "frmewrk/frame.h"

#include "FreeRTOS.h"
#include "task.h"
#include "wm_hal.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

UART_HandleTypeDef huart1;

static const HeapRegion_t heap_regions[] = {
    {(uint8_t *)0x20020000UL, 0x5000},
    {NULL, 0}
};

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
    uint8_t byte;
    (void)argument;

    frame_parser_init(&parser);
    for (;;) {
        const HAL_StatusTypeDef status =
            HAL_UART_Receive(&huart1, &byte, 1u, 20u);
        if (status == HAL_OK) {
#ifdef __MAC_L2__
            app_on_bus_activity(HAL_GetTick());
#endif
            const int result = frame_parser_feed(&parser, byte, &frame);
            if (result == 1) {
                app_on_frame(&frame);
            } else if (result < 0) {
                printf("discarded malformed frame\r\n");
            }
        } else if (status != HAL_TIMEOUT) {
            printf("W806 UART1 receive failed\r\n");
            vTaskDelay(pdMS_TO_TICKS(10u));
        }
    }
}

int main(void)
{
    SystemClock_Config(CPU_CLK_160M);

    vPortDefineHeapRegions(heap_regions);

    huart1.Instance = UART1;
    huart1.Init.BaudRate = APP_W80X_UART_BAUD_RATE;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX | UART_MODE_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    if (HAL_UART_Init(&huart1) != HAL_OK) {
        printf("W806 UART1 initialization failed\r\n");
        for (;;) {
        }
    }

    if (xTaskCreate(frame_rx_task, "frame-rx",
                    APP_W80X_RX_TASK_STACK_SIZE, NULL,
                    APP_W80X_RX_TASK_PRIORITY, NULL) != pdPASS) {
        printf("W806 frame task creation failed\r\n");
        for (;;) {
        }
    }

    vTaskStartScheduler();
    for (;;) {
    }
}

void Error_Handler(void)
{
    for (;;) {
    }
}

void assert_failed(uint8_t *file, uint32_t line)
{
    printf("Wrong parameters value: file %s on line %lu\r\n",
           file, (unsigned long)line);
}
