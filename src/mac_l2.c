#include "frmewrk/mac_l2.h"

#ifdef __MAC_L2__

#include <string.h>

static bool deadline_reached(uint32_t now_ms, uint32_t deadline_ms)
{
    return now_ms == deadline_ms ||
        (uint32_t)(now_ms - deadline_ms) < UINT32_C(0x80000000);
}

static void finish(mac_l2_t *mac, mac_l2_result_t result)
{
    const frame_t completed = mac->pending_frame;
    const uint8_t retries_used = mac->retries_used;
    mac_l2_result_fn callback = mac->on_result;
    void *context = mac->context;

    mac->state = MAC_L2_IDLE;
    mac->wire_length = 0u;
    mac->backoff_armed = false;
    mac->retries_used = 0u;
    callback(context, &completed, result, retries_used);
}

static void schedule_retry_or_finish(mac_l2_t *mac)
{
    if (mac->retries_used >= mac->config.max_retries) {
        finish(mac, MAC_L2_TX_RETRY_EXHAUSTED);
        return;
    }

    ++mac->retries_used;
    mac->state = MAC_L2_WAIT_CHANNEL;
    mac->backoff_armed = false;
}

bool mac_l2_init(mac_l2_t *mac, const mac_l2_config_t *config,
                 mac_l2_write_fn write, mac_l2_random_fn random,
                 mac_l2_result_fn on_result, void *context,
                 uint32_t now_ms)
{
    if (mac == NULL || config == NULL || write == NULL || random == NULL ||
        on_result == NULL || config->bus_idle_ms == 0u ||
        config->backoff_slot_ms == 0u || config->ack_timeout_ms == 0u ||
        config->max_backoff_exponent > 16u) {
        return false;
    }

    const uint64_t backoff_slots =
        (UINT64_C(1) << config->max_backoff_exponent) - 1u;
    const uint64_t max_attempt_delay =
        (uint64_t)config->ifs_ms + backoff_slots * config->backoff_slot_ms;
    if (config->bus_idle_ms >= UINT32_C(0x80000000) ||
        config->ack_timeout_ms >= UINT32_C(0x80000000) ||
        max_attempt_delay >= UINT32_C(0x80000000)) {
        return false;
    }

    memset(mac, 0, sizeof(*mac));
    mac->config = *config;
    mac->write = write;
    mac->random = random;
    mac->on_result = on_result;
    mac->context = context;
    mac->last_activity_ms = now_ms;
    mac->state = MAC_L2_IDLE;
    return true;
}

bool mac_l2_send(mac_l2_t *mac, const frame_t *frame)
{
    if (mac == NULL || frame == NULL || mac->state != MAC_L2_IDLE) {
        return false;
    }

    const size_t wire_length = frame_encode(frame, mac->wire, sizeof(mac->wire));
    if (wire_length == 0u) {
        return false;
    }

    mac->pending_frame = *frame;
    mac->wire_length = wire_length;
    mac->retries_used = 0u;
    mac->backoff_armed = false;
    mac->state = MAC_L2_WAIT_CHANNEL;
    return true;
}

void mac_l2_note_bus_activity(mac_l2_t *mac, uint32_t now_ms)
{
    if (mac == NULL) {
        return;
    }
    mac->last_activity_ms = now_ms;
    if (mac->state == MAC_L2_WAIT_CHANNEL) {
        mac->backoff_armed = false;
    }
}

void mac_l2_poll(mac_l2_t *mac, uint32_t now_ms)
{
    if (mac == NULL || mac->state == MAC_L2_IDLE) {
        return;
    }

    if (mac->state == MAC_L2_WAIT_ACK) {
        if (!deadline_reached(now_ms, mac->ack_deadline_ms)) {
            return;
        }
        schedule_retry_or_finish(mac);
        return;
    }

    if ((uint32_t)(now_ms - mac->last_activity_ms) < mac->config.bus_idle_ms) {
        return;
    }

    if (!mac->backoff_armed) {
        uint32_t exponent = (uint32_t)mac->retries_used + 1u;
        if (exponent > mac->config.max_backoff_exponent) {
            exponent = mac->config.max_backoff_exponent;
        }
        const uint32_t slot_count = UINT32_C(1) << exponent;
        const uint32_t jitter_slots = mac->random(mac->context) % slot_count;
        mac->next_attempt_ms = now_ms + mac->config.ifs_ms +
            jitter_slots * mac->config.backoff_slot_ms;
        mac->backoff_armed = true;
    }

    if (!deadline_reached(now_ms, mac->next_attempt_ms)) {
        return;
    }

    if (!mac->write(mac->context, mac->wire, mac->wire_length)) {
        schedule_retry_or_finish(mac);
        return;
    }

    mac->last_activity_ms = now_ms;
    mac->ack_deadline_ms = now_ms + mac->config.ack_timeout_ms;
    mac->backoff_armed = false;
    mac->state = MAC_L2_WAIT_ACK;
}

bool mac_l2_ack_received(mac_l2_t *mac, uint8_t source_addr, uint8_t seq)
{
    if (mac == NULL || mac->state != MAC_L2_WAIT_ACK ||
        source_addr != mac->pending_frame.dst_addr ||
        seq != mac->pending_frame.seq) {
        return false;
    }

    finish(mac, MAC_L2_TX_ACKED);
    return true;
}

#endif
