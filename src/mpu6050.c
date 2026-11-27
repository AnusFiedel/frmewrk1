#include "frmewrk/mpu6050.h"

#ifdef __MPU6050__

#include <stddef.h>

#define MPU6050_REG_SMPLRT_DIV 0x19u
#define MPU6050_REG_CONFIG 0x1au
#define MPU6050_REG_GYRO_CONFIG 0x1bu
#define MPU6050_REG_ACCEL_CONFIG 0x1cu
#define MPU6050_REG_INT_ENABLE 0x38u
#define MPU6050_REG_INT_STATUS 0x3au
#define MPU6050_REG_ACCEL_XOUT_H 0x3bu
#define MPU6050_REG_PWR_MGMT_1 0x6bu
#define MPU6050_REG_WHO_AM_I 0x75u
#define MPU6050_DEVICE_ID 0x68u
#define MPU6050_DATA_READY_INTERRUPT 0x01u
#define MPU6050_ACCEL_COUNTS_PER_G 16384
#define MPU6050_GYRO_COUNTS_PER_DPS 131

static int16_t decode_i16_be(const uint8_t *data)
{
    const uint16_t raw = (uint16_t)((uint16_t)data[0] << 8) | data[1];
    return raw <= INT16_MAX ? (int16_t)raw
                            : (int16_t)((int32_t)raw - 65536);
}

static int32_t round_divide(int32_t value, int32_t divisor)
{
    return value >= 0 ? (value + divisor / 2) / divisor
                      : (value - divisor / 2) / divisor;
}

static bool read_raw_axes(mpu6050_t *sensor, int16_t raw[7])
{
    uint8_t data[14];
    if (!sensor->read(sensor->bus_context, sensor->address,
                      MPU6050_REG_ACCEL_XOUT_H, data,
                      (uint8_t)sizeof(data))) {
        return false;
    }

    for (uint8_t value = 0u; value < 7u; ++value) {
        raw[value] = decode_i16_be(&data[value * 2u]);
    }
    return true;
}

static void mpu6050_task(void *argument)
{
    mpu6050_t *sensor = argument;
    while (!sensor->stop_requested) {
        (void)ulTaskNotifyTake(pdTRUE,
                               pdMS_TO_TICKS(sensor->sample_interval_ms));
        if (sensor->stop_requested) {
            break;
        }

        mpu6050_sample_t sample;
        const bool success = mpu6050_read_sample(sensor, &sample);
        sensor->callback(sensor->callback_context,
                         success ? MPU6050_TASK_SAMPLE : MPU6050_TASK_ERROR,
                         success ? &sample : NULL);
    }

    sensor->task_handle = NULL;
    vTaskDelete(NULL);
}

bool mpu6050_init(mpu6050_t *sensor, uint8_t address,
                  i2c_register_read_fn read, i2c_register_write_fn write,
                  void *bus_context)
{
    uint8_t device_id;
    const uint8_t wake = 0u;
    const uint8_t sample_rate_divider = 9u;
    const uint8_t dlpf_config = 3u;
    const uint8_t gyro_range = 0u;
    const uint8_t accel_range = 0u;
    const uint8_t int_enable = MPU6050_DATA_READY_INTERRUPT;

    if (sensor == NULL ||
        (address != MPU6050_I2C_ADDRESS_LOW &&
         address != MPU6050_I2C_ADDRESS_HIGH) ||
        read == NULL || write == NULL ||
        !read(bus_context, address, MPU6050_REG_WHO_AM_I, &device_id, 1u) ||
        device_id != MPU6050_DEVICE_ID) {
        return false;
    }

    *sensor = (mpu6050_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .address = address
    };

    if (!write(bus_context, address, MPU6050_REG_PWR_MGMT_1, &wake, 1u) ||
        !write(bus_context, address, MPU6050_REG_CONFIG, &dlpf_config, 1u) ||
        !write(bus_context, address, MPU6050_REG_SMPLRT_DIV,
               &sample_rate_divider, 1u) ||
        !write(bus_context, address, MPU6050_REG_GYRO_CONFIG, &gyro_range,
               1u) ||
        !write(bus_context, address, MPU6050_REG_ACCEL_CONFIG, &accel_range,
               1u) ||
        !write(bus_context, address, MPU6050_REG_INT_ENABLE, &int_enable,
               1u)) {
        return false;
    }

    sensor->initialized = true;
    return true;
}

bool mpu6050_read_sample(mpu6050_t *sensor, mpu6050_sample_t *sample)
{
    uint8_t interrupt_status;
    int16_t raw[7];

    if (sensor == NULL || sample == NULL || !sensor->initialized ||
        !sensor->read(sensor->bus_context, sensor->address,
                      MPU6050_REG_INT_STATUS, &interrupt_status, 1u) ||
        !read_raw_axes(sensor, raw)) {
        return false;
    }

    (void)interrupt_status;
    const int32_t accel_x = (int32_t)raw[0] - sensor->offset_raw[0];
    const int32_t accel_y = (int32_t)raw[1] - sensor->offset_raw[1];
    const int32_t accel_z = (int32_t)raw[2] - sensor->offset_raw[2];
    const int32_t gyro_x = (int32_t)raw[4] - sensor->offset_raw[3];
    const int32_t gyro_y = (int32_t)raw[5] - sensor->offset_raw[4];
    const int32_t gyro_z = (int32_t)raw[6] - sensor->offset_raw[5];
    *sample = (mpu6050_sample_t) {
        .accel_x_mg = round_divide(accel_x * 1000, MPU6050_ACCEL_COUNTS_PER_G),
        .accel_y_mg = round_divide(accel_y * 1000, MPU6050_ACCEL_COUNTS_PER_G),
        .accel_z_mg = round_divide(accel_z * 1000, MPU6050_ACCEL_COUNTS_PER_G),
        .gyro_x_mdps = round_divide(gyro_x * 1000,
                                    MPU6050_GYRO_COUNTS_PER_DPS),
        .gyro_y_mdps = round_divide(gyro_y * 1000,
                                    MPU6050_GYRO_COUNTS_PER_DPS),
        .gyro_z_mdps = round_divide(gyro_z * 1000,
                                    MPU6050_GYRO_COUNTS_PER_DPS),
        .temperature_milli_c =
            36530 + round_divide((int32_t)raw[3] * 1000, 340)
    };
    return true;
}

bool mpu6050_calibrate(mpu6050_t *sensor, uint16_t sample_count)
{
    int64_t sums[6] = {0, 0, 0, 0, 0, 0};
    int32_t offsets[6];

    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL || sample_count == 0u ||
        sample_count > MPU6050_CALIBRATION_MAX_SAMPLES ||
        xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) {
        return false;
    }

    for (uint16_t sample = 0u; sample < sample_count; ++sample) {
        int16_t raw[7];
        if (!read_raw_axes(sensor, raw)) {
            return false;
        }
        for (uint8_t axis = 0u; axis < 3u; ++axis) {
            sums[axis] += raw[axis];
            sums[axis + 3u] += raw[axis + 4u];
        }
        if (sample + 1u < sample_count) {
            vTaskDelay(pdMS_TO_TICKS(10u));
        }
    }

    for (uint8_t axis = 0u; axis < 6u; ++axis) {
        offsets[axis] = (int32_t)(sums[axis] / sample_count);
    }
    offsets[2] -= MPU6050_ACCEL_COUNTS_PER_G;
    for (uint8_t axis = 0u; axis < 6u; ++axis) {
        sensor->offset_raw[axis] = offsets[axis];
    }
    return true;
}

bool mpu6050_start_task(mpu6050_t *sensor, uint32_t sample_interval_ms,
                        uint16_t stack_depth_words, UBaseType_t priority,
                        mpu6050_task_callback_t callback,
                        void *callback_context)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL || sample_interval_ms == 0u ||
        sample_interval_ms > MPU6050_MAX_TASK_INTERVAL_MS ||
        pdMS_TO_TICKS(sample_interval_ms) == 0u ||
        stack_depth_words == 0u || callback == NULL) {
        return false;
    }

    sensor->sample_interval_ms = sample_interval_ms;
    sensor->callback = callback;
    sensor->callback_context = callback_context;
    sensor->stop_requested = false;
    if (xTaskCreate(mpu6050_task, "mpu6050", stack_depth_words, sensor,
                    priority, &sensor->task_handle) != pdPASS) {
        sensor->task_handle = NULL;
        return false;
    }
    return true;
}

bool mpu6050_stop_task(mpu6050_t *sensor)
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

void mpu6050_irq_isr(mpu6050_t *sensor)
{
    if (sensor != NULL && sensor->task_handle != NULL) {
        BaseType_t higher_priority_task_woken = pdFALSE;
        vTaskNotifyGiveFromISR(sensor->task_handle,
                               &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}

#endif
