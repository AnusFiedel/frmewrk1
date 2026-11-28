#include "frmewrk/hal.h"

#include <assert.h>

#ifdef __HAL__

static hal_status_t fake_i2c_read(void *context, uint8_t address,
                                  uint8_t *data, size_t length)
{
    (void)context;
    assert(address == 0x40u);
    assert(length == 2u);
    data[0] = 0x12u;
    data[1] = 0x34u;
    return HAL_OK;
}

static hal_status_t fake_imu_read(void *context,
                                  hal_imu_sample_t *sample)
{
    (void)context;
    sample->x_milli = 100;
    sample->y_milli = -200;
    sample->z_milli = 980;
    return HAL_OK;
}

int main(void)
{
    hal_t hal;
    assert(hal_init(&hal) == HAL_OK);
    assert(hal.i2c_read == NULL);
    assert(hal_i2c_read(&hal, 0x40u, 0, 2u) == HAL_UNSUPPORTED);

    hal.i2c_read = fake_i2c_read;
    uint8_t data[2];
    assert(hal_i2c_read(&hal, 0x40u, data, sizeof(data)) == HAL_OK);
    assert(data[0] == 0x12u && data[1] == 0x34u);

    hal.imu_read = fake_imu_read;
    hal_imu_sample_t sample;
    assert(hal_imu_read(&hal, &sample) == HAL_OK);
    assert(sample.x_milli == 100);
    assert(sample.y_milli == -200);
    assert(sample.z_milli == 980);
    return 0;
}

#endif
