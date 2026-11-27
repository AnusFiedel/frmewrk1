#include "frmewrk/i2c_slave_device.h"

#ifdef __I2C_SLAVE__

#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

#define I2C_SLAVE_IRQ_MASK (I2C_IC_INTR_MASK_M_RX_FULL_BITS | \
                            I2C_IC_INTR_MASK_M_RD_REQ_BITS | \
                            I2C_IC_INTR_MASK_M_STOP_DET_BITS)

static i2c_slave_device_t *volatile active_devices[2];
static bool irq_handlers_installed[2];

static uint16_t next_index(uint16_t index, uint16_t capacity)
{
    ++index;
    return index == capacity ? 0u : index;
}

static bool i2c_pins_valid(i2c_inst_t *i2c, uint8_t sda_pin,
                           uint8_t scl_pin)
{
    static const uint8_t i2c0_sda_pins[] = {0u, 4u, 8u, 12u, 16u, 20u, 24u, 28u};
    static const uint8_t i2c0_scl_pins[] = {1u, 5u, 9u, 13u, 17u, 21u, 25u, 29u};
    static const uint8_t i2c1_sda_pins[] = {2u, 6u, 10u, 14u, 18u, 22u, 26u};
    static const uint8_t i2c1_scl_pins[] = {3u, 7u, 11u, 15u, 19u, 23u, 27u};
    const uint8_t *sda_pins;
    const uint8_t *scl_pins;
    size_t pin_count;

    if (i2c == i2c0) {
        sda_pins = i2c0_sda_pins;
        scl_pins = i2c0_scl_pins;
        pin_count = sizeof(i2c0_sda_pins) / sizeof(i2c0_sda_pins[0]);
    } else if (i2c == i2c1) {
        sda_pins = i2c1_sda_pins;
        scl_pins = i2c1_scl_pins;
        pin_count = sizeof(i2c1_sda_pins) / sizeof(i2c1_sda_pins[0]);
    } else {
        return false;
    }

    bool sda_valid = false;
    bool scl_valid = false;
    for (size_t index = 0u; index < pin_count; ++index) {
        sda_valid = sda_valid || sda_pin == sda_pins[index];
        scl_valid = scl_valid || scl_pin == scl_pins[index];
    }
    return sda_valid && scl_valid && sda_pin != scl_pin;
}

static void service_slave(i2c_slave_device_t *device)
{
    i2c_hw_t *hw = device->i2c->hw;
    const uint32_t status = hw->intr_stat;

    if ((status & I2C_IC_INTR_STAT_R_RX_FULL_BITS) != 0u) {
        while (i2c_get_read_available(device->i2c) != 0u) {
            const uint8_t value = i2c_read_byte_raw(device->i2c);
            const uint16_t next =
                next_index(device->rx_head, device->buffer_capacity);
            if (next == device->rx_tail) {
                ++device->rx_overflows;
            } else {
                device->rx_buffer[device->rx_head] = value;
                __dmb();
                device->rx_head = next;
            }
        }
    }

    if ((status & I2C_IC_INTR_STAT_R_RD_REQ_BITS) != 0u) {
        while (i2c_get_write_available(device->i2c) != 0u) {
            uint8_t value = device->tx_idle_byte;
            if (device->tx_tail != device->tx_head) {
                value = device->tx_buffer[device->tx_tail];
                __dmb();
                device->tx_tail =
                    next_index(device->tx_tail, device->buffer_capacity);
            } else {
                ++device->tx_underruns;
            }
            i2c_write_byte_raw(device->i2c, value);
        }
        (void)hw->clr_rd_req;
    }

    if ((status & I2C_IC_INTR_STAT_R_STOP_DET_BITS) != 0u) {
        ++device->stop_events;
        (void)hw->clr_stop_det;
    }
}

static void i2c0_irq_handler(void)
{
    i2c_slave_device_t *device = active_devices[0];
    if (device != NULL) {
        service_slave(device);
    }
}

static void i2c1_irq_handler(void)
{
    i2c_slave_device_t *device = active_devices[1];
    if (device != NULL) {
        service_slave(device);
    }
}

static uint i2c_irq_number(uint8_t index)
{
    return index == 0u ? I2C0_IRQ : I2C1_IRQ;
}

bool i2c_slave_device_init(i2c_slave_device_t *device, i2c_inst_t *i2c,
                           uint8_t address, uint8_t sda_pin, uint8_t scl_pin,
                           uint32_t baud_rate, uint8_t *rx_buffer,
                           uint8_t *tx_buffer, uint16_t buffer_capacity,
                           uint8_t tx_idle_byte)
{
    if (device == NULL || i2c == NULL || address < 0x08u ||
        address > 0x77u || baud_rate == 0u || baud_rate > 1000000u ||
        !i2c_pins_valid(i2c, sda_pin, scl_pin) ||
        rx_buffer == NULL || tx_buffer == NULL || rx_buffer == tx_buffer ||
        buffer_capacity < 2u || active_devices[i2c_get_index(i2c)] != NULL) {
        return false;
    }

    *device = (i2c_slave_device_t) {
        .i2c = i2c,
        .address = address,
        .sda_pin = sda_pin,
        .scl_pin = scl_pin,
        .rx_buffer = rx_buffer,
        .tx_buffer = tx_buffer,
        .buffer_capacity = buffer_capacity,
        .tx_idle_byte = tx_idle_byte
    };

    if (i2c_init(i2c, baud_rate) == 0u) {
        return false;
    }
    gpio_set_function(sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(sda_pin);
    gpio_pull_up(scl_pin);
    i2c_set_slave_mode(i2c, true, address);
    i2c->hw->rx_tl = 0u;
    i2c->hw->tx_tl = 0u;
    i2c->hw->intr_mask = 0u;

    const uint8_t index = (uint8_t)i2c_get_index(i2c);
    if (!irq_handlers_installed[index]) {
        irq_add_shared_handler(
            i2c_irq_number(index),
            index == 0u ? i2c0_irq_handler : i2c1_irq_handler,
            PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_handlers_installed[index] = true;
    }
    active_devices[index] = device;
    device->initialized = true;
    i2c->hw->intr_mask = I2C_SLAVE_IRQ_MASK;
    irq_set_enabled(i2c_irq_number(index), true);
    return true;
}

size_t i2c_slave_device_read(i2c_slave_device_t *device, uint8_t *data,
                             size_t capacity)
{
    if (device == NULL || !device->initialized ||
        (capacity != 0u && data == NULL)) {
        return 0u;
    }

    size_t read_count = 0u;
    while (read_count < capacity && device->rx_tail != device->rx_head) {
        __dmb();
        data[read_count++] = device->rx_buffer[device->rx_tail];
        __dmb();
        device->rx_tail =
            next_index(device->rx_tail, device->buffer_capacity);
    }
    return read_count;
}

size_t i2c_slave_device_write(i2c_slave_device_t *device,
                              const uint8_t *data, size_t length)
{
    if (device == NULL || !device->initialized ||
        (length != 0u && data == NULL)) {
        return 0u;
    }

    size_t written = 0u;
    const uint16_t old_head = device->tx_head;
    const uint16_t observed_tail = device->tx_tail;
    const uint32_t free_slots =
        ((uint32_t)observed_tail + device->buffer_capacity -
         old_head - 1u) % device->buffer_capacity;
    const size_t write_count =
        length < free_slots ? length : (size_t)free_slots;
    uint16_t new_head = old_head;
    while (written < write_count) {
        device->tx_buffer[new_head] = data[written++];
        new_head = next_index(new_head, device->buffer_capacity);
    }
    __dmb();
    const uint32_t interrupt_state = save_and_disable_interrupts();
    device->tx_head = new_head;
    restore_interrupts(interrupt_state);
    return written;
}

bool i2c_slave_device_get_stats(const i2c_slave_device_t *device,
                                i2c_slave_stats_t *stats)
{
    if (device == NULL || !device->initialized || stats == NULL) {
        return false;
    }
    stats->rx_overflows = device->rx_overflows;
    stats->tx_underruns = device->tx_underruns;
    stats->stop_events = device->stop_events;
    return true;
}

bool i2c_slave_device_deinit(i2c_slave_device_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }
    const uint8_t index = (uint8_t)i2c_get_index(device->i2c);
    if (active_devices[index] != device) {
        return false;
    }

    device->i2c->hw->intr_mask = 0u;
    active_devices[index] = NULL;
    i2c_set_slave_mode(device->i2c, false, 0u);
    i2c_deinit(device->i2c);
    device->initialized = false;
    return true;
}

#endif
