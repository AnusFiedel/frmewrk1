#ifndef FRMEWRK_MAC_L2_H
#define FRMEWRK_MAC_L2_H

#include "frmewrk/config.h"

#ifdef __MAC_L2__

#include "frmewrk/frame.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MAC_L2_TX_ACKED,
    MAC_L2_TX_RETRY_EXHAUSTED
} mac_l2_result_t;

typedef struct {
    uint32_t bus_idle_ms;
    uint32_t ifs_ms;
    uint32_t backoff_slot_ms;
    uint32_t ack_timeout_ms;
    uint8_t max_backoff_exponent;
    uint8_t max_retries;
} mac_l2_config_t;

/* write returns true only after accepting the entire frame without blocking. */
typedef bool (*mac_l2_write_fn)(void *context, const uint8_t *bytes, size_t length);
typedef uint32_t (*mac_l2_random_fn)(void *context);
typedef void (*mac_l2_result_fn)(void *context, const frame_t *frame,
                                 mac_l2_result_t result, uint8_t retries_used);

typedef enum {
    MAC_L2_IDLE,
    MAC_L2_WAIT_CHANNEL,
    MAC_L2_WAIT_ACK
} mac_l2_state_t;

typedef struct {
    mac_l2_config_t config;
    mac_l2_write_fn write;
    mac_l2_random_fn random;
    mac_l2_result_fn on_result;
    void *context;
    frame_t pending_frame;
    uint8_t wire[FRAME_MAX_WIRE_SIZE];
    size_t wire_length;
    uint8_t retries_used;
    uint32_t last_activity_ms;
    uint32_t next_attempt_ms;
    uint32_t ack_deadline_ms;
    mac_l2_state_t state;
    bool backoff_armed;
} mac_l2_t;

bool mac_l2_init(mac_l2_t *mac, const mac_l2_config_t *config,
                 mac_l2_write_fn write, mac_l2_random_fn random,
                 mac_l2_result_fn on_result, void *context,
                 uint32_t now_ms);
bool mac_l2_send(mac_l2_t *mac, const frame_t *frame);

/* Call for every received bus byte; all API calls must be serialized. */
void mac_l2_note_bus_activity(mac_l2_t *mac, uint32_t now_ms);

/* Call regularly from task context to advance transmission/retry state. */
void mac_l2_poll(mac_l2_t *mac, uint32_t now_ms);

/* ACK encoding is application-defined; report a decoded ACK to this function. */
bool mac_l2_ack_received(mac_l2_t *mac, uint8_t source_addr, uint8_t seq);

#endif

#endif
