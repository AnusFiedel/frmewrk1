#include "frmewrk/softuart.h"

#include <assert.h>

#ifdef __SOFTUART__

int main(void)
{
    softuart_t bus;
    assert(softuart_init(&bus, 115200u));
    assert(!softuart_init(&bus, 0u));

    softuart_channel_t *channel = &bus.channel[0];
    channel->tx_enabled = true;
    assert(softuart_write(&bus, 0u, 0x41u));
    assert(softuart_write(&bus, 0u, 0x42u));
    assert(!softuart_write(&bus, 1u, 0x43u));

    channel->rx_enabled = true;
    channel->rx_buffer[channel->rx_head] = 0x55u;
    channel->rx_head = 1u;
    assert(softuart_available(&bus, 0u) == 1u);
    uint8_t byte;
    assert(softuart_read(&bus, 0u, &byte));
    assert(byte == 0x55u);
    assert(softuart_available(&bus, 0u) == 0u);

    assert(softuart_rx_dropped(&bus, 0u) == 0u);
    assert(softuart_framing_errors(&bus, 0u) == 0u);
    softuart_deinit(&bus);
    return 0;
}

#endif
