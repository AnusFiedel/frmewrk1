#include "frmewrk/ld2410.h"

#ifdef __LD2410__

#include "hardware/irq.h"
#include "pico/time.h"

#include <stddef.h>

#define LD2410_FRAME_HEADER_SIZE 4u
#define LD2410_FRAME_FOOTER_SIZE 4u
#define LD2410_MAX_DATA_LENGTH 64u
#define LD2410_MIN_REPORT_DATA_LENGTH 10u
#define LD2410_SYNC_0 0xf4u
#define LD2410_SYNC_1 0xf3u
#define LD2410_SYNC_2 0xf2u
#define LD2410_SYNC_3 0xf1u
#define LD2410_TAIL_0 0xf8u
#define LD2410_TAIL_1 0xf7u
#define LD2410_TAIL_2 0xf6u
#define LD2410_TAIL_3 0xf5u
#define LD2410_DATA_REPORT 0x02u

static ld2410_t *volatile active_sensor;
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

static uint irq_number(const ld2410_t *sensor)
{
    return sensor->uart == uart0 ? UART0_IRQ : UART1_IRQ;
}

static void uart_rx_irq_handler_for_sensor(void)
{
    ld2410_t *sensor = active_sensor;
    if (sensor == NULL) {
        return;
    }

    uint8_t bytes[16];
    BaseType_t higher_priority_task_woken = pdFALSE;
    while (uart_is_readable(sensor->uart)) {
        size_t count = 0u;
        while (count < sizeof(bytes) && uart_is_readable(sensor->uart)) {
            bytes[count++] = (uint8_t)uart_getc(sensor->uart);
        }
        const size_t sent = xStreamBufferSendFromISR(
            sensor->rx_stream, bytes, count, &higher_priority_task_woken);
        sensor->dropped_uart_bytes += (uint32_t)(count - sent);
    }
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

bool ld2410_init(ld2410_t *sensor, uart_inst_t *uart, uint8_t tx_pin,
                 uint8_t rx_pin, uint32_t baud_rate,
                 uint16_t rx_buffer_size)
{
    if (sensor == NULL || baud_rate == 0u || rx_buffer_size < 32u ||
        !uart_pins_valid(uart, tx_pin, rx_pin)) {
        return false;
    }

    *sensor = (ld2410_t) {
        .uart = uart,
        .baud_rate = baud_rate,
        .tx_pin = tx_pin,
        .rx_pin = rx_pin,
        .rx_buffer_size = rx_buffer_size
    };
    sensor->rx_stream = xStreamBufferCreate(rx_buffer_size, 1u);
    if (sensor->rx_stream == NULL) {
        return false;
    }
    if (uart_init(uart, baud_rate) == 0u) {
        vStreamBufferDelete(sensor->rx_stream);
        sensor->rx_stream = NULL;
        return false;
    }
    uart_set_pin(uart, tx_pin, rx_pin,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_set_format(uart, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart, true);
    sensor->initialized = true;
    return true;
}

static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[1] << 8) | data[0];
}

static bool parse_report(ld2410_t *sensor, ld2410_sample_t *sample)
{
    const uint8_t data_length = sensor->frame_buffer[4];
    const uint8_t *data = &sensor->frame_buffer[6];
    if (data_length < LD2410_MIN_REPORT_DATA_LENGTH ||
        data[0] != LD2410_DATA_REPORT) {
        return false;
    }

    const uint8_t state = data[1];
    const uint8_t moving_energy = data[4];
    const uint8_t stationary_energy = data[7];
    if (state > 3u || moving_energy > 100u || stationary_energy > 100u) {
        return false;
    }

    *sample = (ld2410_sample_t) {
        .timestamp_ms = (uint32_t)to_ms_since_boot(get_absolute_time()),
        .moving_distance_cm = read_u16_le(&data[2]),
        .stationary_distance_cm = read_u16_le(&data[5]),
        .detection_distance_cm = read_u16_le(&data[8]),
        .target_state = state,
        .moving_energy = moving_energy,
        .stationary_energy = stationary_energy,
        .moving_target = (state & 0x01u) != 0u,
        .stationary_target = (state & 0x02u) != 0u
    };
    return true;
}

static void reset_parser(ld2410_t *sensor, uint8_t next_byte)
{
    sensor->frame_length = next_byte == LD2410_SYNC_0 ? 1u : 0u;
    sensor->expected_frame_length = 0u;
    if (sensor->frame_length != 0u) {
        sensor->frame_buffer[0] = next_byte;
    }
}

static void process_frame_byte(ld2410_t *sensor, uint8_t byte)
{
    static const uint8_t header[LD2410_FRAME_HEADER_SIZE] = {
        LD2410_SYNC_0, LD2410_SYNC_1, LD2410_SYNC_2, LD2410_SYNC_3
    };

    if (sensor->frame_length < LD2410_FRAME_HEADER_SIZE) {
        if (byte == header[sensor->frame_length]) {
            sensor->frame_buffer[sensor->frame_length++] = byte;
        } else {
            reset_parser(sensor, byte);
        }
        return;
    }

    if (sensor->frame_length >= sizeof(sensor->frame_buffer)) {
        ++sensor->malformed_frames;
        reset_parser(sensor, byte);
        return;
    }
    sensor->frame_buffer[sensor->frame_length++] = byte;

    if (sensor->frame_length == 6u) {
        const uint16_t data_length = read_u16_le(&sensor->frame_buffer[4]);
        if (data_length == 0u || data_length > LD2410_MAX_DATA_LENGTH) {
            ++sensor->malformed_frames;
            reset_parser(sensor, byte);
            return;
        }
        sensor->expected_frame_length = (uint8_t)(
            LD2410_FRAME_HEADER_SIZE + 2u + data_length +
            LD2410_FRAME_FOOTER_SIZE);
    }

    if (sensor->expected_frame_length == 0u ||
        sensor->frame_length < sensor->expected_frame_length) {
        return;
    }

    const uint8_t *tail =
        &sensor->frame_buffer[sensor->expected_frame_length -
                              LD2410_FRAME_FOOTER_SIZE];
    if (tail[0] != LD2410_TAIL_0 || tail[1] != LD2410_TAIL_1 ||
        tail[2] != LD2410_TAIL_2 || tail[3] != LD2410_TAIL_3) {
        ++sensor->malformed_frames;
        reset_parser(sensor, byte);
        return;
    }

    ld2410_sample_t sample;
    if (parse_report(sensor, &sample)) {
        sensor->callback(sensor->callback_context, &sample);
    } else if (sensor->frame_buffer[6] == LD2410_DATA_REPORT) {
        ++sensor->malformed_frames;
    }
    reset_parser(sensor, 0u);
}

static void ld2410_task(void *argument)
{
    ld2410_t *sensor = argument;
    const uint irq = irq_number(sensor);
    if (sensor->stop_requested) {
        sensor->task_handle = NULL;
        active_sensor = NULL;
        vTaskDelete(NULL);
        return;
    }

    if (!irq_handler_installed) {
        irq_add_shared_handler(irq, uart_rx_irq_handler_for_sensor,
                               PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_handler_installed = true;
    }
    uart_set_irq_enables(sensor->uart, true, false);
    irq_set_enabled(irq, true);

    uint8_t bytes[32];
    for (;;) {
        const size_t count = xStreamBufferReceive(
            sensor->rx_stream, bytes, sizeof(bytes), pdMS_TO_TICKS(20u));
        for (size_t index = 0u; index < count; ++index) {
            process_frame_byte(sensor, bytes[index]);
        }
        if (sensor->stop_requested &&
            xStreamBufferBytesAvailable(sensor->rx_stream) == 0u) {
            break;
        }
    }

    uart_set_irq_enables(sensor->uart, false, false);
    irq_remove_handler(irq, uart_rx_irq_handler_for_sensor);
    irq_handler_installed = false;
    sensor->task_handle = NULL;
    active_sensor = NULL;
    vTaskDelete(NULL);
}

bool ld2410_start_task(ld2410_t *sensor, uint16_t stack_depth_words,
                       UBaseType_t priority,
                       ld2410_sample_callback_t callback,
                       void *callback_context)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL || active_sensor != NULL ||
        stack_depth_words == 0u || callback == NULL) {
        return false;
    }
    sensor->callback = callback;
    sensor->callback_context = callback_context;
    sensor->stop_requested = false;
    active_sensor = sensor;
    if (xTaskCreate(ld2410_task, "ld2410", stack_depth_words, sensor,
                    priority, &sensor->task_handle) != pdPASS) {
        sensor->task_handle = NULL;
        active_sensor = NULL;
        return false;
    }
    return true;
}

bool ld2410_stop_task(ld2410_t *sensor)
{
    if (sensor == NULL || !sensor->initialized) {
        return false;
    }
    if (sensor->task_handle == NULL) {
        return true;
    }
    uart_set_irq_enables(sensor->uart, false, false);
    sensor->stop_requested = true;
    return true;
}

bool ld2410_get_stats(const ld2410_t *sensor, uint32_t *dropped_uart_bytes,
                      uint32_t *malformed_frames)
{
    if (sensor == NULL || dropped_uart_bytes == NULL ||
        malformed_frames == NULL) {
        return false;
    }
    *dropped_uart_bytes = sensor->dropped_uart_bytes;
    *malformed_frames = sensor->malformed_frames;
    return true;
}

#endif
