#include "frmewrk/spi_slave_device.h"

#ifdef __SPI_SLAVE__

#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

#define SPI_SLAVE_IRQ_MASK (SPI_SSPIMSC_RORIM_BITS | \
                            SPI_SSPIMSC_RTIM_BITS | \
                            SPI_SSPIMSC_RXIM_BITS)

static spi_slave_device_t *volatile active_devices[2];
static bool irq_handlers_installed[2];

static uint16_t next_index(uint16_t index, uint16_t capacity)
{
    ++index;
    return index == capacity ? 0u : index;
}

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pin == pins[index]) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(spi_inst_t *spi, uint8_t rx_pin, uint8_t sck_pin,
                           uint8_t tx_pin, uint8_t cs_pin)
{
    static const uint8_t spi0_rx_pins[] = {0u, 4u, 16u, 20u};
    static const uint8_t spi0_sck_pins[] = {2u, 6u, 18u, 22u};
    static const uint8_t spi0_tx_pins[] = {3u, 7u, 19u, 23u};
    static const uint8_t spi0_cs_pins[] = {1u, 5u, 17u, 21u};
    static const uint8_t spi1_rx_pins[] = {8u, 12u, 24u, 28u};
    static const uint8_t spi1_sck_pins[] = {10u, 14u, 26u};
    static const uint8_t spi1_tx_pins[] = {11u, 15u, 27u};
    static const uint8_t spi1_cs_pins[] = {9u, 13u, 25u, 29u};
    const uint8_t *rx_pins;
    const uint8_t *sck_pins;
    const uint8_t *tx_pins;
    const uint8_t *cs_pins;
    size_t rx_count;
    size_t sck_count;
    size_t tx_count;
    size_t cs_count;

    if (spi == spi0) {
        rx_pins = spi0_rx_pins;
        sck_pins = spi0_sck_pins;
        tx_pins = spi0_tx_pins;
        cs_pins = spi0_cs_pins;
        rx_count = sizeof(spi0_rx_pins) / sizeof(spi0_rx_pins[0]);
        sck_count = sizeof(spi0_sck_pins) / sizeof(spi0_sck_pins[0]);
        tx_count = sizeof(spi0_tx_pins) / sizeof(spi0_tx_pins[0]);
        cs_count = sizeof(spi0_cs_pins) / sizeof(spi0_cs_pins[0]);
    } else if (spi == spi1) {
        rx_pins = spi1_rx_pins;
        sck_pins = spi1_sck_pins;
        tx_pins = spi1_tx_pins;
        cs_pins = spi1_cs_pins;
        rx_count = sizeof(spi1_rx_pins) / sizeof(spi1_rx_pins[0]);
        sck_count = sizeof(spi1_sck_pins) / sizeof(spi1_sck_pins[0]);
        tx_count = sizeof(spi1_tx_pins) / sizeof(spi1_tx_pins[0]);
        cs_count = sizeof(spi1_cs_pins) / sizeof(spi1_cs_pins[0]);
    } else {
        return false;
    }

    return pin_in_list(rx_pins, rx_count, rx_pin) &&
        pin_in_list(sck_pins, sck_count, sck_pin) &&
        pin_in_list(tx_pins, tx_count, tx_pin) &&
        pin_in_list(cs_pins, cs_count, cs_pin) &&
        rx_pin != sck_pin && rx_pin != tx_pin && rx_pin != cs_pin &&
        sck_pin != tx_pin && sck_pin != cs_pin && tx_pin != cs_pin;
}

static void fill_tx_fifo(spi_slave_device_t *device)
{
    while (spi_is_writable(device->spi) &&
           device->tx_tail != device->tx_head) {
        const uint8_t value = device->tx_buffer[device->tx_tail];
        __dmb();
        device->tx_tail =
            next_index(device->tx_tail, device->buffer_capacity);
        spi_get_hw(device->spi)->dr = value;
    }
    if (device->tx_tail == device->tx_head) {
        spi_get_hw(device->spi)->imsc &= ~SPI_SSPIMSC_TXIM_BITS;
    } else {
        spi_get_hw(device->spi)->imsc |= SPI_SSPIMSC_TXIM_BITS;
    }
}

static void service_spi(spi_slave_device_t *device)
{
    spi_hw_t *hw = spi_get_hw(device->spi);
    const uint32_t status = hw->mis;

    if ((status & SPI_SSPMIS_RORMIS_BITS) != 0u) {
        ++device->rx_overruns;
        hw->icr = SPI_SSPICR_RORIC_BITS;
    }
    if ((status & SPI_SSPMIS_RTMIS_BITS) != 0u) {
        ++device->rx_timeouts;
        hw->icr = SPI_SSPICR_RTIC_BITS;
    }

    while (spi_is_readable(device->spi)) {
        const uint8_t value = (uint8_t)hw->dr;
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

    if ((status & SPI_SSPMIS_TXMIS_BITS) != 0u) {
        fill_tx_fifo(device);
    }
}

static void spi0_irq_handler(void)
{
    spi_slave_device_t *device = active_devices[0];
    if (device != NULL) {
        service_spi(device);
    }
}

static void spi1_irq_handler(void)
{
    spi_slave_device_t *device = active_devices[1];
    if (device != NULL) {
        service_spi(device);
    }
}

static uint spi_irq_number(uint8_t index)
{
    return index == 0u ? SPI0_IRQ : SPI1_IRQ;
}

bool spi_slave_device_init(spi_slave_device_t *device, spi_inst_t *spi,
                           uint8_t rx_pin, uint8_t sck_pin, uint8_t tx_pin,
                           uint8_t cs_pin, uint32_t baud_rate,
                           spi_cpol_t polarity, spi_cpha_t phase,
                           uint8_t *rx_buffer, uint8_t *tx_buffer,
                           uint16_t buffer_capacity)
{
    if (device == NULL || spi == NULL ||
        !spi_pins_valid(spi, rx_pin, sck_pin, tx_pin, cs_pin) ||
        baud_rate == 0u || rx_buffer == NULL || tx_buffer == NULL ||
        rx_buffer == tx_buffer || buffer_capacity < 2u ||
        (polarity != SPI_CPOL_0 && polarity != SPI_CPOL_1) ||
        (phase != SPI_CPHA_0 && phase != SPI_CPHA_1) ||
        active_devices[spi_get_index(spi)] != NULL) {
        return false;
    }

    *device = (spi_slave_device_t) {
        .spi = spi,
        .rx_pin = rx_pin,
        .sck_pin = sck_pin,
        .tx_pin = tx_pin,
        .cs_pin = cs_pin,
        .rx_buffer = rx_buffer,
        .tx_buffer = tx_buffer,
        .buffer_capacity = buffer_capacity
    };

    if (spi_init(spi, baud_rate) == 0u) {
        return false;
    }
    spi_set_format(spi, 8u, polarity, phase, SPI_MSB_FIRST);
    spi_set_slave(spi, true);
    gpio_set_function(rx_pin, GPIO_FUNC_SPI);
    gpio_set_function(sck_pin, GPIO_FUNC_SPI);
    gpio_set_function(tx_pin, GPIO_FUNC_SPI);
    gpio_set_function(cs_pin, GPIO_FUNC_SPI);

    const uint8_t index = (uint8_t)spi_get_index(spi);
    if (!irq_handlers_installed[index]) {
        irq_add_shared_handler(
            spi_irq_number(index),
            index == 0u ? spi0_irq_handler : spi1_irq_handler,
            PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_handlers_installed[index] = true;
    }
    active_devices[index] = device;
    device->initialized = true;
    spi_get_hw(spi)->imsc = SPI_SLAVE_IRQ_MASK;
    irq_set_enabled(spi_irq_number(index), true);
    return true;
}

size_t spi_slave_device_read(spi_slave_device_t *device, uint8_t *data,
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

size_t spi_slave_device_write(spi_slave_device_t *device,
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
    fill_tx_fifo(device);
    restore_interrupts(interrupt_state);
    return written;
}

bool spi_slave_device_get_stats(const spi_slave_device_t *device,
                                spi_slave_stats_t *stats)
{
    if (device == NULL || !device->initialized || stats == NULL) {
        return false;
    }
    stats->rx_overflows = device->rx_overflows;
    stats->rx_timeouts = device->rx_timeouts;
    stats->rx_overruns = device->rx_overruns;
    return true;
}

bool spi_slave_device_deinit(spi_slave_device_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }
    const uint8_t index = (uint8_t)spi_get_index(device->spi);
    if (active_devices[index] != device) {
        return false;
    }

    spi_get_hw(device->spi)->imsc = 0u;
    active_devices[index] = NULL;
    spi_set_slave(device->spi, false);
    spi_deinit(device->spi);
    device->initialized = false;
    return true;
}

#endif
