#include "frmewrk/adxl345.h"

#ifdef __ADXL345__

#include <stddef.h>

#define ADXL345_REG_DEVID 0x00u
#define ADXL345_REG_BW_RATE 0x2cu
#define ADXL345_REG_POWER_CTL 0x2du
#define ADXL345_REG_INT_ENABLE 0x2eu
#define ADXL345_REG_INT_MAP 0x2fu
#define ADXL345_REG_INT_SOURCE 0x30u
#define ADXL345_REG_DATA_FORMAT 0x31u
#define ADXL345_REG_DATAX0 0x32u
#define ADXL345_DEVICE_ID 0xe5u
#define ADXL345_BANDWIDTH_100_HZ 0x0au
#define ADXL345_DATA_READY_INTERRUPT 0x80u
#define ADXL345_FULL_RESOLUTION_2G 0x08u
#define ADXL345_MEASURE 0x08u
#define ADXL345_COUNTS_PER_G 256

static int16_t decode_i16_le(const uint8_t *data)
{
    const uint16_t raw = (uint16_t)((uint16_t)data[1] << 8) | data[0];
    return raw <= INT16_MAX ? (int16_t)raw
                            : (int16_t)((int32_t)raw - 65536);
}

static int32_t raw_to_mg(int32_t raw)
{
    const int32_t scaled = raw * 39;
    return scaled >= 0 ? (scaled + 5) / 10 : (scaled - 5) / 10;
}

static bool read_raw_axes(adxl345_t *sensor, int16_t axes[3])
{
    uint8_t data[6];
    if (!sensor->read(sensor->bus_context, sensor->address,
                      ADXL345_REG_DATAX0,
                      data, (uint8_t)sizeof(data))) {
        return false;
    }

    for (uint8_t axis = 0u; axis < 3u; ++axis) {
        axes[axis] = decode_i16_le(&data[axis * 2u]);
    }
    return true;
}

static void adxl345_task(void *argument)
{
    adxl345_t *sensor = argument;
    while (!sensor->stop_requested) {
        (void)ulTaskNotifyTake(pdTRUE,
                               pdMS_TO_TICKS(sensor->sample_interval_ms));
        if (sensor->stop_requested) {
            break;
        }

        adxl345_sample_t sample;
        const bool success = adxl345_read_sample(sensor, &sample);
        sensor->callback(sensor->callback_context,
                         success ? ADXL345_TASK_SAMPLE : ADXL345_TASK_ERROR,
                         success ? &sample : NULL);
    }

    sensor->task_handle = NULL;
    vTaskDelete(NULL);
}

bool adxl345_init(adxl345_t *sensor, uint8_t address,
                  i2c_register_read_fn read, i2c_register_write_fn write,
                  void *bus_context)
{
    uint8_t device_id;
    const uint8_t standby = 0u;
    const uint8_t bandwidth = ADXL345_BANDWIDTH_100_HZ;
    const uint8_t data_format = ADXL345_FULL_RESOLUTION_2G;
    const uint8_t int_map = 0u;
    const uint8_t int_enable = ADXL345_DATA_READY_INTERRUPT;
    const uint8_t measure = ADXL345_MEASURE;

    if (sensor == NULL ||
        (address != ADXL345_I2C_ADDRESS_LOW &&
         address != ADXL345_I2C_ADDRESS_HIGH) ||
        read == NULL || write == NULL ||
        !read(bus_context, address, ADXL345_REG_DEVID, &device_id, 1u) ||
        device_id != ADXL345_DEVICE_ID) {
        return false;
    }

    *sensor = (adxl345_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .address = address
    };

    if (!write(bus_context, address, ADXL345_REG_POWER_CTL, &standby, 1u) ||
        !write(bus_context, address, ADXL345_REG_BW_RATE, &bandwidth, 1u) ||
        !write(bus_context, address, ADXL345_REG_DATA_FORMAT, &data_format,
               1u) ||
        !write(bus_context, address, ADXL345_REG_INT_MAP, &int_map, 1u) ||
        !write(bus_context, address, ADXL345_REG_INT_ENABLE, &int_enable,
               1u) ||
        !write(bus_context, address, ADXL345_REG_POWER_CTL, &measure, 1u)) {
        return false;
    }

    sensor->initialized = true;
    return true;
}

bool adxl345_read_sample(adxl345_t *sensor, adxl345_sample_t *sample)
{
    uint8_t interrupt_source;
    int16_t raw[3];

    if (sensor == NULL || sample == NULL || !sensor->initialized ||
        !sensor->read(sensor->bus_context, sensor->address,
                      ADXL345_REG_INT_SOURCE, &interrupt_source, 1u) ||
        !read_raw_axes(sensor, raw)) {
        return false;
    }

    (void)interrupt_source;
    *sample = (adxl345_sample_t) {
        .x_mg = raw_to_mg((int32_t)raw[0] - sensor->offset_raw[0]),
        .y_mg = raw_to_mg((int32_t)raw[1] - sensor->offset_raw[1]),
        .z_mg = raw_to_mg((int32_t)raw[2] - sensor->offset_raw[2])
    };
    return true;
}

bool adxl345_calibrate(adxl345_t *sensor, uint16_t sample_count)
{
    int64_t sums[3] = {0, 0, 0};
    int32_t offsets[3];

    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL || sample_count == 0u ||
        sample_count > ADXL345_CALIBRATION_MAX_SAMPLES ||
        xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) {
        return false;
    }

    for (uint16_t sample = 0u; sample < sample_count; ++sample) {
        int16_t raw[3];
        if (!read_raw_axes(sensor, raw)) {
            return false;
        }
        for (uint8_t axis = 0u; axis < 3u; ++axis) {
            sums[axis] += raw[axis];
        }
        if (sample + 1u < sample_count) {
            vTaskDelay(pdMS_TO_TICKS(10u));
        }
    }

    for (uint8_t axis = 0u; axis < 3u; ++axis) {
        offsets[axis] = (int32_t)(sums[axis] / sample_count);
    }
    offsets[2] -= ADXL345_COUNTS_PER_G;
    for (uint8_t axis = 0u; axis < 3u; ++axis) {
        sensor->offset_raw[axis] = offsets[axis];
    }
    return true;
}

bool adxl345_start_task(adxl345_t *sensor, uint32_t sample_interval_ms,
                        uint16_t stack_depth_words,
                        UBaseType_t priority,
                        adxl345_task_callback_t callback,
                        void *callback_context)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL || sample_interval_ms == 0u ||
        sample_interval_ms > ADXL345_MAX_TASK_INTERVAL_MS ||
        pdMS_TO_TICKS(sample_interval_ms) == 0u ||
        stack_depth_words == 0u || callback == NULL) {
        return false;
    }

    sensor->sample_interval_ms = sample_interval_ms;
    sensor->callback = callback;
    sensor->callback_context = callback_context;
    sensor->stop_requested = false;
    if (xTaskCreate(adxl345_task, "adxl345", stack_depth_words, sensor,
                    priority, &sensor->task_handle) != pdPASS) {
        sensor->task_handle = NULL;
        return false;
    }
    return true;
}

bool adxl345_stop_task(adxl345_t *sensor)
{
    if (sensor == NULL || !sensor->initialized) {
        return false;
    }
    if (sensor->task_handle == NULL) {
        return true;
    }

    sensor->stop_requested = true;
    xTaskNotifyGive(sensor->task_handle);
    return true;
}

void adxl345_irq_isr(adxl345_t *sensor)
{
    if (sensor != NULL && sensor->task_handle != NULL) {
        BaseType_t higher_priority_task_woken = pdFALSE;
        vTaskNotifyGiveFromISR(sensor->task_handle,
                               &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}

#endif
