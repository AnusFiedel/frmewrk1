#ifndef FRMEWRK_MPU6050_H
#define FRMEWRK_MPU6050_H

#include "frmewrk/config.h"

#ifdef __MPU6050__

#include "frmewrk/i2c_registers.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#define MPU6050_I2C_ADDRESS_LOW 0x68u
#define MPU6050_I2C_ADDRESS_HIGH 0x69u
#define MPU6050_CALIBRATION_MAX_SAMPLES 256u
#define MPU6050_MAX_TASK_INTERVAL_MS 60000u

typedef struct {
    int32_t accel_x_mg;
    int32_t accel_y_mg;
    int32_t accel_z_mg;
    int32_t gyro_x_mdps;
    int32_t gyro_y_mdps;
    int32_t gyro_z_mdps;
    int32_t temperature_milli_c;
} mpu6050_sample_t;

typedef enum {
    MPU6050_TASK_SAMPLE,
    MPU6050_TASK_ERROR
} mpu6050_task_event_t;

typedef void (*mpu6050_task_callback_t)(
    void *context, mpu6050_task_event_t event,
    const mpu6050_sample_t *sample);

typedef struct {
    i2c_register_read_fn read;
    i2c_register_write_fn write;
    void *bus_context;
    void *callback_context;
    mpu6050_task_callback_t callback;
    TaskHandle_t task_handle;
    uint32_t sample_interval_ms;
    int32_t offset_raw[6];
    uint8_t address;
    volatile bool stop_requested;
    bool initialized;
} mpu6050_t;

bool mpu6050_init(mpu6050_t *sensor, uint8_t address,
                  i2c_register_read_fn read, i2c_register_write_fn write,
                  void *bus_context);
bool mpu6050_read_sample(mpu6050_t *sensor, mpu6050_sample_t *sample);
bool mpu6050_calibrate(mpu6050_t *sensor, uint16_t sample_count);
bool mpu6050_start_task(mpu6050_t *sensor, uint32_t sample_interval_ms,
                        uint16_t stack_depth_words, UBaseType_t priority,
                        mpu6050_task_callback_t callback,
                        void *callback_context);
bool mpu6050_stop_task(mpu6050_t *sensor);

/* Call from the configured GPIO ISR; this function is ISR-safe. */
void mpu6050_irq_isr(mpu6050_t *sensor);

#endif

#endif
