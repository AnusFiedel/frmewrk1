#ifndef FRMEWRK_ADXL345_H
#define FRMEWRK_ADXL345_H

#include "frmewrk/config.h"

#ifdef __ADXL345__

#include "frmewrk/i2c_registers.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#define ADXL345_I2C_ADDRESS_LOW 0x53u
#define ADXL345_I2C_ADDRESS_HIGH 0x1du
#define ADXL345_CALIBRATION_MAX_SAMPLES 256u
#define ADXL345_MAX_TASK_INTERVAL_MS 60000u

typedef struct {
    int32_t x_mg;
    int32_t y_mg;
    int32_t z_mg;
} adxl345_sample_t;

typedef enum {
    ADXL345_TASK_SAMPLE,
    ADXL345_TASK_ERROR
} adxl345_task_event_t;

typedef void (*adxl345_task_callback_t)(
    void *context, adxl345_task_event_t event,
    const adxl345_sample_t *sample);

typedef struct {
    i2c_register_read_fn read;
    i2c_register_write_fn write;
    void *bus_context;
    void *callback_context;
    adxl345_task_callback_t callback;
    TaskHandle_t task_handle;
    uint32_t sample_interval_ms;
    int32_t offset_raw[3];
    uint8_t address;
    volatile bool stop_requested;
    bool initialized;
} adxl345_t;

bool adxl345_init(adxl345_t *sensor, uint8_t address,
                  i2c_register_read_fn read, i2c_register_write_fn write,
                  void *bus_context);
bool adxl345_read_sample(adxl345_t *sensor, adxl345_sample_t *sample);
bool adxl345_calibrate(adxl345_t *sensor, uint16_t sample_count);
bool adxl345_start_task(adxl345_t *sensor, uint32_t sample_interval_ms,
                        uint16_t stack_depth_words,
                        UBaseType_t priority,
                        adxl345_task_callback_t callback,
                        void *callback_context);
bool adxl345_stop_task(adxl345_t *sensor);

/* Call from the configured GPIO ISR; this function is ISR-safe. */
void adxl345_irq_isr(adxl345_t *sensor);

#endif

#endif
