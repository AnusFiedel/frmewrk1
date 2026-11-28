#include "frmewrk/softuart.h"

#ifdef __SOFTUART__

#include <stddef.h>
#include <string.h>

static uint16_t ring_next(uint16_t index)
{
    ++index;
    return index == SOFTUART_TX_BUFFER_SIZE ? 0u : index;
}

static bool tx_queue(softuart_channel_t *channel, uint8_t byte)
{
    const uint16_t next = ring_next(channel->tx_head);
    if (next == channel->tx_tail) {
        return false;
    }
    channel->tx_buffer[channel->tx_head] = byte;
    channel->tx_head = next;
    return true;
}

#ifdef __PICO__
#include "hardware/gpio.h"
#include "hardware/timer.h"

static softuart_t *active_bus;

static bool rx_queue(softuart_channel_t *channel, uint8_t byte)
{
    const uint16_t next = ring_next(channel->rx_head);
    if (next == channel->rx_tail) {
        ++channel->rx_dropped;
        return false;
    }
    channel->rx_buffer[channel->rx_head] = byte;
    channel->rx_head = next;
    return true;
}

static softuart_channel_t *find_rx_channel(uint gpio)
{
    if (active_bus == NULL) {
        return NULL;
    }
    for (uint8_t i = 0u; i < SOFTUART_CHANNEL_COUNT; ++i) {
        softuart_channel_t *channel = &active_bus->channel[i];
        if (channel->rx_enabled && channel->rx_pin == gpio) {
            return channel;
        }
    }
    return NULL;
}

static void softuart_gpio_callback(uint gpio, uint32_t events)
{
    if ((events & GPIO_IRQ_EDGE_FALL) == 0u) {
        return;
    }
    softuart_channel_t *channel = find_rx_channel(gpio);
    if (channel != NULL && channel->rx_state == SOFTUART_RX_IDLE) {
        channel->rx_state = SOFTUART_RX_START;
        channel->rx_wait_half_ticks = 3u;
        channel->rx_bit = 0u;
        channel->rx_data = 0u;
    }
}

static void service_tx(softuart_t *bus)
{
    for (uint8_t i = 0u; i < SOFTUART_CHANNEL_COUNT; ++i) {
        softuart_channel_t *channel = &bus->channel[i];
        if (!channel->tx_enabled) {
            continue;
        }
        if (channel->tx_state == SOFTUART_TX_IDLE) {
            if (channel->tx_tail != channel->tx_head) {
                channel->tx_data = channel->tx_buffer[channel->tx_tail];
                channel->tx_tail = ring_next(channel->tx_tail);
                gpio_put(channel->tx_pin, 0u);
                channel->tx_bit = 0u;
                channel->tx_half_ticks = 2u;
                channel->tx_state = SOFTUART_TX_DATA;
            }
            continue;
        }
        if (channel->tx_half_ticks != 0u) {
            --channel->tx_half_ticks;
            if (channel->tx_half_ticks != 0u) {
                continue;
            }
        }
        if (channel->tx_state == SOFTUART_TX_DATA) {
            if (channel->tx_bit < 8u) {
                gpio_put(channel->tx_pin,
                         (channel->tx_data & (UINT16_C(1) << channel->tx_bit)) != 0u);
                ++channel->tx_bit;
                channel->tx_half_ticks = 2u;
            } else {
                gpio_put(channel->tx_pin, 1u);
                channel->tx_half_ticks = 2u;
                channel->tx_state = SOFTUART_TX_STOP;
            }
        } else if (channel->tx_state == SOFTUART_TX_STOP) {
            channel->tx_state = SOFTUART_TX_IDLE;
        }
    }
}

static void service_rx(softuart_t *bus)
{
    for (uint8_t i = 0u; i < SOFTUART_CHANNEL_COUNT; ++i) {
        softuart_channel_t *channel = &bus->channel[i];
        if (!channel->rx_enabled ||
            channel->rx_state == SOFTUART_RX_IDLE) {
            continue;
        }
        if (channel->rx_wait_half_ticks != 0u) {
            --channel->rx_wait_half_ticks;
        }
        if (channel->rx_wait_half_ticks != 0u) {
            continue;
        }

        if (channel->rx_state == SOFTUART_RX_START) {
            if (gpio_get(channel->rx_pin)) {
                ++channel->rx_framing_errors;
                channel->rx_state = SOFTUART_RX_IDLE;
            } else {
                channel->rx_state = SOFTUART_RX_DATA;
                channel->rx_wait_half_ticks = 2u;
            }
        } else if (channel->rx_state == SOFTUART_RX_DATA) {
            if (channel->rx_bit < 8u) {
                if (gpio_get(channel->rx_pin)) {
                    channel->rx_data |= (uint8_t)(1u << channel->rx_bit);
                }
                ++channel->rx_bit;
                channel->rx_wait_half_ticks = 2u;
                channel->rx_state = SOFTUART_RX_DATA;
            } else {
                channel->rx_state = SOFTUART_RX_STOP;
                channel->rx_wait_half_ticks = 2u;
            }
        } else if (channel->rx_state == SOFTUART_RX_STOP) {
            if (!gpio_get(channel->rx_pin)) {
                ++channel->rx_framing_errors;
            } else {
                rx_queue(channel, channel->rx_data);
            }
            channel->rx_state = SOFTUART_RX_IDLE;
        }
    }
}

static bool repeating_timer_callback(repeating_timer_t *timer, void *user_data)
{
    (void)timer;
    softuart_t *bus = user_data;
    service_tx(bus);
    service_rx(bus);
    return true;
}

static bool channel_pins_valid(uint8_t tx_pin, uint8_t rx_pin)
{
    return tx_pin < NUM_BANK0_GPIOS &&
        rx_pin < NUM_BANK0_GPIOS &&
        tx_pin != rx_pin;
}

bool softuart_init(softuart_t *bus, uint32_t baud_rate)
{
    if (bus == NULL || baud_rate < 300u || baud_rate > 500000u ||
        active_bus != NULL) {
        return false;
    }
    memset(bus, 0, sizeof(*bus));
    bus->baud_rate = baud_rate;
    bus->half_bit_us =
        (UINT32_C(500000) + baud_rate / 2u) / baud_rate;
    if (bus->half_bit_us == 0u) {
        return false;
    }
    if (!add_repeating_timer_us(-(int64_t)bus->half_bit_us,
                                repeating_timer_callback, bus,
                                &bus->timer)) {
        return false;
    }
    gpio_set_irq_enabled_with_callback(
        0u, GPIO_IRQ_EDGE_FALL, true, softuart_gpio_callback);
    gpio_set_irq_enabled(0u, GPIO_IRQ_EDGE_FALL, false);
    active_bus = bus;
    bus->initialized = true;
    return true;
}

bool softuart_configure_channel(softuart_t *bus, uint8_t index,
                                uint8_t tx_pin, uint8_t rx_pin)
{
    if (bus == NULL || !bus->initialized ||
        index >= SOFTUART_CHANNEL_COUNT ||
        !channel_pins_valid(tx_pin, rx_pin)) {
        return false;
    }
    for (uint8_t i = 0u; i < SOFTUART_CHANNEL_COUNT; ++i) {
        if (i != index &&
            ((bus->channel[i].tx_enabled &&
              (bus->channel[i].tx_pin == tx_pin ||
               bus->channel[i].tx_pin == rx_pin)) ||
             (bus->channel[i].rx_enabled &&
              (bus->channel[i].rx_pin == tx_pin ||
               bus->channel[i].rx_pin == rx_pin)))) {
            return false;
        }
    }

    softuart_channel_t *channel = &bus->channel[index];
    memset(channel, 0, sizeof(*channel));
    channel->tx_pin = tx_pin;
    channel->rx_pin = rx_pin;
    channel->tx_enabled = true;
    channel->rx_enabled = true;
    gpio_init(tx_pin);
    gpio_set_dir(tx_pin, GPIO_OUT);
    gpio_put(tx_pin, 1u);
    gpio_init(rx_pin);
    gpio_set_dir(rx_pin, GPIO_IN);
    gpio_pull_up(rx_pin);
    gpio_set_irq_enabled(rx_pin, GPIO_IRQ_EDGE_FALL, true);
    channel->rx_state = SOFTUART_RX_IDLE;
    channel->tx_state = SOFTUART_TX_IDLE;
    return true;
}

void softuart_deinit(softuart_t *bus)
{
    if (bus == NULL || !bus->initialized) {
        return;
    }
    cancel_repeating_timer(&bus->timer);
    for (uint8_t i = 0u; i < SOFTUART_CHANNEL_COUNT; ++i) {
        softuart_channel_t *channel = &bus->channel[i];
        if (channel->rx_enabled) {
            gpio_set_irq_enabled(channel->rx_pin, GPIO_IRQ_EDGE_FALL,
                                 false);
        }
    }
    if (active_bus == bus) {
        active_bus = NULL;
    }
    bus->initialized = false;
}

#else

bool softuart_init(softuart_t *bus, uint32_t baud_rate)
{
    if (bus == NULL || baud_rate == 0u) {
        return false;
    }
    memset(bus, 0, sizeof(*bus));
    bus->baud_rate = baud_rate;
    bus->half_bit_us =
        (UINT32_C(500000) + baud_rate / 2u) / baud_rate;
    bus->initialized = true;
    return bus->half_bit_us != 0u;
}

void softuart_deinit(softuart_t *bus)
{
    if (bus != NULL) {
        bus->initialized = false;
    }
}

#endif

bool softuart_disable_channel(softuart_t *bus, uint8_t index)
{
    if (bus == NULL || !bus->initialized ||
        index >= SOFTUART_CHANNEL_COUNT) {
        return false;
    }
    softuart_channel_t *channel = &bus->channel[index];
#ifdef __PICO__
    if (channel->rx_enabled) {
        gpio_set_irq_enabled(channel->rx_pin, GPIO_IRQ_EDGE_FALL, false);
    }
#endif
    memset(channel, 0, sizeof(*channel));
    return true;
}

bool softuart_write(softuart_t *bus, uint8_t index, uint8_t byte)
{
    if (bus == NULL || !bus->initialized ||
        index >= SOFTUART_CHANNEL_COUNT ||
        !bus->channel[index].tx_enabled) {
        return false;
    }
    return tx_queue(&bus->channel[index], byte);
}

uint16_t softuart_write_bytes(softuart_t *bus, uint8_t index,
                              const uint8_t *data, uint16_t length)
{
    if (bus == NULL || data == NULL) {
        return 0u;
    }
    uint16_t written = 0u;
    while (written < length &&
           softuart_write(bus, index, data[written])) {
        ++written;
    }
    return written;
}

uint16_t softuart_available(const softuart_t *bus, uint8_t index)
{
    if (bus == NULL || !bus->initialized ||
        index >= SOFTUART_CHANNEL_COUNT) {
        return 0u;
    }
    const softuart_channel_t *channel = &bus->channel[index];
    if (channel->rx_tail <= channel->rx_head) {
        return (uint16_t)(channel->rx_head - channel->rx_tail);
    }
    return (uint16_t)(SOFTUART_RX_BUFFER_SIZE -
                      (channel->rx_tail - channel->rx_head));
}

bool softuart_read(softuart_t *bus, uint8_t index, uint8_t *byte)
{
    if (bus == NULL || byte == NULL || !bus->initialized ||
        index >= SOFTUART_CHANNEL_COUNT ||
        bus->channel[index].rx_tail == bus->channel[index].rx_head) {
        return false;
    }
    softuart_channel_t *channel = &bus->channel[index];
    *byte = channel->rx_buffer[channel->rx_tail];
    channel->rx_tail = ring_next(channel->rx_tail);
    return true;
}

uint32_t softuart_rx_dropped(const softuart_t *bus, uint8_t index)
{
    if (bus == NULL || index >= SOFTUART_CHANNEL_COUNT) {
        return 0u;
    }
    return bus->channel[index].rx_dropped;
}

uint32_t softuart_framing_errors(const softuart_t *bus, uint8_t index)
{
    if (bus == NULL || index >= SOFTUART_CHANNEL_COUNT) {
        return 0u;
    }
    return bus->channel[index].rx_framing_errors;
}

#endif
