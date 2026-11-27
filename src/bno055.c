#include "frmewrk/bno055.h"

#ifdef __BNO055__

#include "pico/stdlib.h"

#include <stddef.h>

#define BNO055_REG_CHIP_ID 0x00u
#define BNO055_REG_PAGE_ID 0x07u
#define BNO055_REG_ACCEL_DATA 0x08u
#define BNO055_REG_EULER_DATA 0x1au
#define BNO055_REG_GYRO_DATA 0x14u
#define BNO055_REG_TEMP 0x34u
#define BNO055_REG_CALIB_STAT 0x35u
#define BNO055_REG_INT_STATUS 0x37u
#define BNO055_REG_UNIT_SEL 0x3bu
#define BNO055_REG_OPR_MODE 0x3du
#define BNO055_REG_PWR_MODE 0x3eu
#define BNO055_REG_OFFSET_DATA 0x55u
#define BNO055_REG_INT_MASK 0x0fu
#define BNO055_REG_INT_ENABLE 0x10u
#define BNO055_CHIP_ID 0xa0u
#define BNO055_PAGE_ZERO 0u
#define BNO055_PAGE_ONE 1u
#define BNO055_OPERATION_CONFIG 0u
#define BNO055_OPERATION_NDOF 0x0cu
#define BNO055_POWER_NORMAL 0u
#define BNO055_IRQ_NOTIFY_BIT (1u << 0)

static int16_t decode_i16_le(const uint8_t *data)
{
    const uint16_t raw = (uint16_t)((uint16_t)data[1] << 8) | data[0];
    return raw <= INT16_MAX ? (int16_t)raw
                            : (int16_t)((int32_t)raw - 65536);
}

static int32_t round_divide(int32_t value, int32_t divisor)
{
    return value >= 0 ? (value + divisor / 2) / divisor
                      : (value - divisor / 2) / divisor;
}

static bool write_register(bno055_t *sensor, uint8_t reg, uint8_t value)
{
    return sensor->write(sensor->bus_context, sensor->address, reg, &value, 1u);
}

static bool set_operation_mode(bno055_t *sensor, uint8_t mode,
                               uint32_t wait_ms)
{
    if (!write_register(sensor, BNO055_REG_OPR_MODE, mode)) {
        return false;
    }
    busy_wait_ms(wait_ms);
    return true;
}

bool bno055_init(bno055_t *sensor, uint8_t address,
                 i2c_register_read_fn read, i2c_register_write_fn write,
                 void *bus_context)
{
    uint8_t chip_id;
    const uint8_t page_zero = BNO055_PAGE_ZERO;
    const uint8_t power_normal = BNO055_POWER_NORMAL;
    const uint8_t units_si = 0u;

    if (sensor == NULL ||
        (address != BNO055_I2C_ADDRESS_LOW &&
         address != BNO055_I2C_ADDRESS_HIGH) ||
        read == NULL || write == NULL ||
        !read(bus_context, address, BNO055_REG_CHIP_ID, &chip_id, 1u) ||
        chip_id != BNO055_CHIP_ID) {
        return false;
    }

    *sensor = (bno055_t) {
        .read = read,
        .write = write,
        .bus_context = bus_context,
        .address = address
    };

    if (!write_register(sensor, BNO055_REG_PAGE_ID, page_zero) ||
        !set_operation_mode(sensor, BNO055_OPERATION_CONFIG, 25u) ||
        !write_register(sensor, BNO055_REG_PWR_MODE, power_normal) ||
        !write_register(sensor, BNO055_REG_UNIT_SEL, units_si) ||
        !write_register(sensor, BNO055_REG_PAGE_ID, page_zero) ||
        !set_operation_mode(sensor, BNO055_OPERATION_NDOF, 20u)) {
        return false;
    }

    sensor->initialized = true;
    return true;
}

bool bno055_read_sample(bno055_t *sensor, bno055_sample_t *sample)
{
    uint8_t acceleration[6];
    uint8_t gyro[6];
    uint8_t euler[6];
    uint8_t calibration_status;
    uint8_t temperature;

    if (sensor == NULL || sample == NULL || !sensor->initialized ||
        !sensor->read(sensor->bus_context, sensor->address,
                      BNO055_REG_ACCEL_DATA, acceleration, 6u) ||
        !sensor->read(sensor->bus_context, sensor->address,
                      BNO055_REG_GYRO_DATA, gyro, 6u) ||
        !sensor->read(sensor->bus_context, sensor->address,
                      BNO055_REG_EULER_DATA, euler, 6u) ||
        !sensor->read(sensor->bus_context, sensor->address,
                      BNO055_REG_TEMP, &temperature, 1u) ||
        !sensor->read(sensor->bus_context, sensor->address,
                      BNO055_REG_CALIB_STAT, &calibration_status, 1u)) {
        return false;
    }

    const int16_t temp_c = temperature < 128u
        ? (int16_t)temperature : (int16_t)((int16_t)temperature - 256);
    *sample = (bno055_sample_t) {
        .acceleration_milli_m_s2 = {
            (int32_t)decode_i16_le(&acceleration[0]) * 10,
            (int32_t)decode_i16_le(&acceleration[2]) * 10,
            (int32_t)decode_i16_le(&acceleration[4]) * 10
        },
        .angular_rate_milli_dps = {
            round_divide((int32_t)decode_i16_le(&gyro[0]) * 1000, 16),
            round_divide((int32_t)decode_i16_le(&gyro[2]) * 1000, 16),
            round_divide((int32_t)decode_i16_le(&gyro[4]) * 1000, 16)
        },
        .euler_centi_degrees = {
            round_divide((int32_t)decode_i16_le(&euler[0]) * 100, 16),
            round_divide((int32_t)decode_i16_le(&euler[2]) * 100, 16),
            round_divide((int32_t)decode_i16_le(&euler[4]) * 100, 16)
        },
        .temperature_milli_c = (int32_t)temp_c * 1000,
        .calibration_system = (uint8_t)(calibration_status >> 6),
        .calibration_gyro = (uint8_t)((calibration_status >> 4) & 0x03u),
        .calibration_accel = (uint8_t)((calibration_status >> 2) & 0x03u),
        .calibration_mag = (uint8_t)(calibration_status & 0x03u)
    };
    return true;
}

bool bno055_get_calibration_status(bno055_t *sensor, uint8_t *system,
                                   uint8_t *gyro, uint8_t *accel,
                                   uint8_t *mag)
{
    uint8_t status;
    if (sensor == NULL || !sensor->initialized || system == NULL ||
        gyro == NULL || accel == NULL || mag == NULL ||
        !sensor->read(sensor->bus_context, sensor->address,
                      BNO055_REG_CALIB_STAT, &status, 1u)) {
        return false;
    }

    *system = (uint8_t)(status >> 6);
    *gyro = (uint8_t)((status >> 4) & 0x03u);
    *accel = (uint8_t)((status >> 2) & 0x03u);
    *mag = (uint8_t)(status & 0x03u);
    return true;
}

bool bno055_save_calibration(bno055_t *sensor,
                             bno055_calibration_data_t *calibration)
{
    uint8_t status;
    if (sensor == NULL || calibration == NULL || !sensor->initialized ||
        sensor->task_handle != NULL ||
        !sensor->read(sensor->bus_context, sensor->address,
                      BNO055_REG_CALIB_STAT, &status, 1u) ||
        status != 0xffu) {
        return false;
    }
    return sensor->read(sensor->bus_context, sensor->address,
                        BNO055_REG_OFFSET_DATA, calibration->bytes,
                        BNO055_CALIBRATION_DATA_SIZE);
}

bool bno055_restore_calibration(bno055_t *sensor,
                                const bno055_calibration_data_t *calibration)
{
    bool write_ok = false;
    bool page_ok;
    bool restore_mode_ok;
    if (sensor == NULL || calibration == NULL || !sensor->initialized ||
        sensor->task_handle != NULL) {
        return false;
    }

    if (!set_operation_mode(sensor, BNO055_OPERATION_CONFIG, 25u)) {
        return false;
    }
    page_ok = write_register(sensor, BNO055_REG_PAGE_ID, BNO055_PAGE_ZERO);
    if (page_ok) {
        write_ok = sensor->write(sensor->bus_context, sensor->address,
                                 BNO055_REG_OFFSET_DATA, calibration->bytes,
                                 BNO055_CALIBRATION_DATA_SIZE);
    }
    restore_mode_ok =
        set_operation_mode(sensor, BNO055_OPERATION_NDOF, 20u);
    return page_ok && write_ok && restore_mode_ok;
}

bool bno055_set_interrupts(bno055_t *sensor, uint8_t interrupt_mask)
{
    bool page_one_ok;
    bool interrupt_enable_ok = false;
    bool interrupt_mask_ok = false;
    bool page_zero_ok;
    bool restore_mode_ok;
    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL ||
        (interrupt_mask & (uint8_t)~BNO055_INTERRUPT_MASK_ALL) != 0u) {
        return false;
    }
    if (!set_operation_mode(sensor, BNO055_OPERATION_CONFIG, 25u)) {
        return false;
    }

    page_one_ok =
        write_register(sensor, BNO055_REG_PAGE_ID, BNO055_PAGE_ONE);
    if (page_one_ok) {
        interrupt_enable_ok =
            write_register(sensor, BNO055_REG_INT_ENABLE, interrupt_mask);
        interrupt_mask_ok =
            write_register(sensor, BNO055_REG_INT_MASK, interrupt_mask);
    }
    page_zero_ok =
        write_register(sensor, BNO055_REG_PAGE_ID, BNO055_PAGE_ZERO);
    restore_mode_ok =
        set_operation_mode(sensor, BNO055_OPERATION_NDOF, 20u);
    return page_one_ok && interrupt_enable_ok && interrupt_mask_ok &&
        page_zero_ok && restore_mode_ok;
}

static void bno055_task(void *argument)
{
    bno055_t *sensor = argument;
    while (!sensor->stop_requested) {
        uint32_t notification = 0u;
        (void)xTaskNotifyWait(0u, UINT32_MAX, &notification,
                              pdMS_TO_TICKS(sensor->sample_interval_ms));
        if (sensor->stop_requested) {
            break;
        }

        bno055_sample_t sample;
        bool success = bno055_read_sample(sensor, &sample);
        if (success && (notification & BNO055_IRQ_NOTIFY_BIT) != 0u) {
            success = sensor->read(sensor->bus_context, sensor->address,
                                   BNO055_REG_INT_STATUS,
                                   &sample.interrupt_status, 1u);
        }
        const bno055_task_event_t event = !success ? BNO055_TASK_ERROR :
            (notification & BNO055_IRQ_NOTIFY_BIT) != 0u
                ? BNO055_TASK_INTERRUPT : BNO055_TASK_SAMPLE;
        sensor->callback(sensor->callback_context, event,
                         success ? &sample : NULL);
    }

    sensor->task_handle = NULL;
    vTaskDelete(NULL);
}

bool bno055_start_task(bno055_t *sensor, uint32_t sample_interval_ms,
                       uint16_t stack_depth_words, UBaseType_t priority,
                       bno055_task_callback_t callback,
                       void *callback_context)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL || sample_interval_ms == 0u ||
        sample_interval_ms > BNO055_MAX_TASK_INTERVAL_MS ||
        pdMS_TO_TICKS(sample_interval_ms) == 0u ||
        stack_depth_words == 0u || callback == NULL) {
        return false;
    }

    sensor->sample_interval_ms = sample_interval_ms;
    sensor->callback = callback;
    sensor->callback_context = callback_context;
    sensor->stop_requested = false;
    if (xTaskCreate(bno055_task, "bno055", stack_depth_words, sensor,
                    priority, &sensor->task_handle) != pdPASS) {
        sensor->task_handle = NULL;
        return false;
    }
    return true;
}

bool bno055_stop_task(bno055_t *sensor)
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

void bno055_irq_isr(bno055_t *sensor)
{
    if (sensor != NULL && sensor->task_handle != NULL) {
        BaseType_t higher_priority_task_woken = pdFALSE;
        (void)xTaskNotifyFromISR(sensor->task_handle, BNO055_IRQ_NOTIFY_BIT,
                                 eSetBits, &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}

#endif
