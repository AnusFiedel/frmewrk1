#include "frmewrk/mac_l2.h"

#include <assert.h>
#include <string.h>

#ifdef __MAC_L2__

typedef struct {
    uint32_t random_value;
    unsigned int transmissions;
    unsigned int completions;
    mac_l2_result_t last_result;
    uint8_t last_retries;
    size_t last_wire_length;
} test_context_t;

static bool write_frame(void *context, const uint8_t *bytes, size_t length)
{
    test_context_t *test = context;
    assert(bytes != NULL);
    assert(length > 0u);
    ++test->transmissions;
    test->last_wire_length = length;
    return true;
}

static uint32_t random_value(void *context)
{
    return ((test_context_t *)context)->random_value;
}

static void on_result(void *context, const frame_t *frame,
                      mac_l2_result_t result, uint8_t retries_used)
{
    test_context_t *test = context;
    assert(frame != NULL);
    ++test->completions;
    test->last_result = result;
    test->last_retries = retries_used;
}

static mac_l2_config_t test_config(uint8_t retries)
{
    const mac_l2_config_t config = {
        .bus_idle_ms = 5u,
        .ifs_ms = 2u,
        .backoff_slot_ms = 3u,
        .ack_timeout_ms = 20u,
        .max_backoff_exponent = 2u,
        .max_retries = retries
    };
    return config;
}

static frame_t test_frame(void)
{
    const frame_t frame = {
        .dst_addr = 0x22u,
        .src_addr = 0x11u,
        .seq = 7u,
        .payload_len = 1u,
        .payload = {0x42u}
    };
    return frame;
}

static void test_idle_ifs_jitter_and_ack(void)
{
    test_context_t test = {.random_value = 1u};
    mac_l2_t mac;
    const mac_l2_config_t config = test_config(3u);
    const frame_t frame = test_frame();

    assert(mac_l2_init(&mac, &config, write_frame, random_value,
                       on_result, &test, 0u));
    assert(mac_l2_send(&mac, &frame));
    assert(!mac_l2_send(&mac, &frame));

    mac_l2_poll(&mac, 4u);
    assert(test.transmissions == 0u);
    mac_l2_poll(&mac, 5u);
    assert(test.transmissions == 0u);
    mac_l2_poll(&mac, 9u);
    assert(test.transmissions == 0u);
    mac_l2_poll(&mac, 10u);
    assert(test.transmissions == 1u);
    assert(test.last_wire_length > 0u);

    assert(!mac_l2_ack_received(&mac, 0x33u, frame.seq));
    assert(!mac_l2_ack_received(&mac, frame.dst_addr, (uint8_t)(frame.seq + 1u)));
    assert(mac_l2_ack_received(&mac, frame.dst_addr, frame.seq));
    assert(test.completions == 1u);
    assert(test.last_result == MAC_L2_TX_ACKED);
    assert(test.last_retries == 0u);
}

static void test_bus_activity_restarts_idle_and_retry_backoff(void)
{
    test_context_t test = {.random_value = 0u};
    mac_l2_t mac;
    const mac_l2_config_t config = test_config(1u);
    const frame_t frame = test_frame();

    assert(mac_l2_init(&mac, &config, write_frame, random_value,
                       on_result, &test, 0u));
    assert(mac_l2_send(&mac, &frame));
    mac_l2_poll(&mac, 5u);
    mac_l2_note_bus_activity(&mac, 6u);
    mac_l2_poll(&mac, 10u);
    assert(test.transmissions == 0u);
    mac_l2_poll(&mac, 11u);
    assert(test.transmissions == 0u);
    mac_l2_poll(&mac, 13u);
    assert(test.transmissions == 1u);

    mac_l2_poll(&mac, 32u);
    assert(test.transmissions == 1u);
    mac_l2_poll(&mac, 33u);
    assert(test.transmissions == 1u);
    mac_l2_poll(&mac, 35u);
    assert(test.transmissions == 1u);
    mac_l2_poll(&mac, 37u);
    assert(test.transmissions == 2u);
    assert(mac_l2_ack_received(&mac, frame.dst_addr, frame.seq));
    assert(test.last_retries == 1u);
}

static void test_retry_exhaustion_and_invalid_config(void)
{
    test_context_t test = {.random_value = 0u};
    mac_l2_t mac;
    mac_l2_config_t config = test_config(0u);
    const frame_t frame = test_frame();

    assert(!mac_l2_init(&mac, &config, NULL, random_value,
                        on_result, &test, 0u));
    config = test_config(1u);
    config.max_backoff_exponent = 17u;
    assert(!mac_l2_init(&mac, &config, write_frame, random_value,
                        on_result, &test, 0u));
    config = test_config(0u);
    assert(mac_l2_init(&mac, &config, write_frame, random_value,
                       on_result, &test, 0u));
    assert(mac_l2_send(&mac, &frame));
    mac_l2_poll(&mac, 11u);
    assert(test.transmissions == 0u);
    mac_l2_poll(&mac, 13u);
    assert(test.transmissions == 1u);
    mac_l2_poll(&mac, 33u);
    assert(test.completions == 1u);
    assert(test.last_result == MAC_L2_TX_RETRY_EXHAUSTED);
    assert(test.last_retries == 0u);
}

int main(void)
{
    test_idle_ifs_jitter_and_ack();
    test_bus_activity_restarts_idle_and_retry_backoff();
    test_retry_exhaustion_and_invalid_config();
    return 0;
}

#endif
