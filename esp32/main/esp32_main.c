#include "frmewrk/config.h"
#include "frmewrk/frame.h"

#include "driver/uart.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stddef.h>
#include <stdint.h>

static const char *TAG = "frmewrk1";

#if APP_ESP32_UART_INDEX == 0
#define APP_ESP32_UART_PORT UART_NUM_0
#elif APP_ESP32_UART_INDEX == 1
#define APP_ESP32_UART_PORT UART_NUM_1
#elif APP_ESP32_UART_INDEX == 2
#define APP_ESP32_UART_PORT UART_NUM_2
#else
#error "APP_ESP32_UART_INDEX must be 0, 1, or 2"
#endif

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
    uint8_t bytes[64];
    (void)argument;

    frame_parser_init(&parser);
    for (;;) {
        const int count = uart_read_bytes(
            APP_ESP32_UART_PORT, bytes, sizeof(bytes), pdMS_TO_TICKS(20u));
        if (count < 0) {
            ESP_LOGE(TAG, "UART receive failed");
            vTaskDelay(pdMS_TO_TICKS(10u));
            continue;
        }

        for (int index = 0; index < count; ++index) {
#ifdef __MAC_L2__
            app_on_bus_activity(
                (uint32_t)(esp_timer_get_time() / INT64_C(1000)));
#endif
            const int result =
                frame_parser_feed(&parser, bytes[index], &frame);
            if (result == 1) {
                app_on_frame(&frame);
            } else if (result < 0) {
                ESP_LOGW(TAG, "discarded malformed frame");
            }
        }
    }
}

void app_main(void)
{
    const uart_config_t uart_config = {
        .baud_rate = APP_ESP32_UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT
    };

    ESP_ERROR_CHECK(uart_driver_install(
        APP_ESP32_UART_PORT, APP_ESP32_UART_RX_BUFFER_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(APP_ESP32_UART_PORT, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(
        APP_ESP32_UART_PORT, APP_ESP32_UART_TX_PIN, APP_ESP32_UART_RX_PIN,
        UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    if (xTaskCreate(frame_rx_task, "frame-rx",
                    APP_ESP32_RX_TASK_STACK_SIZE, NULL,
                    APP_ESP32_RX_TASK_PRIORITY, NULL) != pdPASS) {
        ESP_ERROR_CHECK(ESP_FAIL);
    }
}
