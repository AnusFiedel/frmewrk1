#ifndef FRMEWRK_BNO055_H
#define FRMEWRK_BNO055_H

#include "frmewrk/config.h"

#ifdef __BNO055__

#include "frmewrk/i2c_registers.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#define BNO055_I2C_ADDRESS_LOW 0x28u
#define BNO055_I2C_ADDRESS_HIGH 0x29u
#define BNO055_MAX_TASK_INTERVAL_MS 60000u
#define BNO055_CALIBRATION_DATA_SIZE 22u

#define BNO055_INTERRUPT_ACCEL_NO_MOTION 0x40u
#define BNO055_INTERRUPT_ACCEL_HIGH_G 0x20u
#define BNO055_INTERRUPT_GYRO_HIGH_RATE 0x08u
#define BNO055_INTERRUPT_GYRO_AM 0x04u
#define BNO055_INTERRUPT_GYRO_DATA_READY 0x02u
#define BNO055_INTERRUPT_ACCEL_BSX_DATA_READY 0x01u
#define BNO055_INTERRUPT_MASK_ALL 0x6fu

typedef struct {
    uint8_t bytes[BNO055_CALIBRATION_DATA_SIZE];
} bno055_calibration_data_t;

typedef struct {
    int32_t acceleration_milli_m_s2[3];
    int32_t angular_rate_milli_dps[3];
    int32_t euler_centi_degrees[3];
    int32_t temperature_milli_c;
    uint8_t calibration_system;
    uint8_t calibration_gyro;
    uint8_t calibration_accel;
    uint8_t calibration_mag;
    uint8_t interrupt_status;
} bno055_sample_t;

typedef enum {
    BNO055_TASK_SAMPLE,
    BNO055_TASK_INTERRUPT,
    BNO055_TASK_ERROR
} bno055_task_event_t;

typedef void (*bno055_task_callback_t)(
    void *context, bno055_task_event_t event,
    const bno055_sample_t *sample);

typedef struct {
    i2c_register_read_fn read;
    i2c_register_write_fn write;
    void *bus_context;
    void *callback_context;
    bno055_task_callback_t callback;
    TaskHandle_t task_handle;
    uint32_t sample_interval_ms;
    uint8_t address;
    volatile bool stop_requested;
    bool initialized;
} bno055_t;

bool bno055_init(bno055_t *sensor, uint8_t address,
                 i2c_register_read_fn read, i2c_register_write_fn write,
                 void *bus_context);
bool bno055_read_sample(bno055_t *sensor, bno055_sample_t *sample);
bool bno055_get_calibration_status(bno055_t *sensor, uint8_t *system,
                                   uint8_t *gyro, uint8_t *accel,
                                   uint8_t *mag);
bool bno055_save_calibration(bno055_t *sensor,
                             bno055_calibration_data_t *calibration);
bool bno055_restore_calibration(bno055_t *sensor,
                                const bno055_calibration_data_t *calibration);
bool bno055_set_interrupts(bno055_t *sensor, uint8_t interrupt_mask);
bool bno055_start_task(bno055_t *sensor, uint32_t sample_interval_ms,
                       uint16_t stack_depth_words, UBaseType_t priority,
                       bno055_task_callback_t callback,
                       void *callback_context);
bool bno055_stop_task(bno055_t *sensor);

/* Call from the configured GPIO ISR; this function is ISR-safe. */
void bno055_irq_isr(bno055_t *sensor);

#endif

#endif
