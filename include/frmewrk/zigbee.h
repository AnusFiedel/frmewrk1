#ifndef FRMEWRK_ZIGBEE_H
#define FRMEWRK_ZIGBEE_H

#include "frmewrk/config.h"

#ifdef __ZIGBEE__

#include "frmewrk/cc2531_znp.h"

#include <stdbool.h>
#include <stdint.h>

#define ZIGBEE_MAX_CLUSTERS 32u
#define ZIGBEE_MAX_PAYLOAD 240u

typedef enum {
    ZIGBEE_STATE_STOPPED = 0,
    ZIGBEE_STATE_CONFIGURING,
    ZIGBEE_STATE_REGISTERING_ENDPOINT,
    ZIGBEE_STATE_STARTING_NETWORK,
    ZIGBEE_STATE_NETWORK_STARTED,
    ZIGBEE_STATE_ERROR
} zigbee_state_t;

typedef struct {
    uint8_t endpoint;
    uint16_t profile_id;
    uint16_t device_id;
    uint8_t device_version;
    uint16_t pan_id;
    uint32_t channel_mask;
    uint16_t startup_delay_ms;
    const uint16_t *input_clusters;
    uint8_t input_cluster_count;
    const uint16_t *output_clusters;
    uint8_t output_cluster_count;
} zigbee_coordinator_config_t;

typedef struct {
    uint16_t source_address;
    uint16_t cluster_id;
    uint8_t source_endpoint;
    uint8_t destination_endpoint;
    uint8_t link_quality;
    bool was_broadcast;
    bool security_used;
} zigbee_message_info_t;

typedef void (*zigbee_state_callback_t)(void *context, zigbee_state_t state);
typedef void (*zigbee_message_callback_t)(
    void *context, const zigbee_message_info_t *info,
    const uint8_t *data, uint8_t length);
typedef void (*zigbee_send_confirm_callback_t)(
    void *context, uint8_t status, uint8_t transaction_id);

typedef struct {
    cc2531_znp_t *transport;
    zigbee_state_callback_t state_callback;
    zigbee_message_callback_t message_callback;
    zigbee_send_confirm_callback_t send_confirm_callback;
    void *callback_context;
    volatile zigbee_state_t state;
    uint16_t pan_id;
    uint16_t startup_delay_ms;
    uint32_t channel_mask;
    uint16_t profile_id;
    uint16_t device_id;
    uint8_t device_version;
    uint8_t endpoint;
    uint8_t input_cluster_count;
    uint8_t output_cluster_count;
    uint16_t input_clusters[ZIGBEE_MAX_CLUSTERS];
    uint16_t output_clusters[ZIGBEE_MAX_CLUSTERS];
    uint8_t command_stage;
    uint8_t next_transaction_id;
    bool initialized;
    volatile bool started;
} zigbee_coordinator_t;

bool zigbee_coordinator_init(
    zigbee_coordinator_t *coordinator, cc2531_znp_t *transport,
    const zigbee_coordinator_config_t *config,
    zigbee_state_callback_t state_callback,
    zigbee_message_callback_t message_callback,
    zigbee_send_confirm_callback_t send_confirm_callback,
    void *callback_context);
bool zigbee_coordinator_start(zigbee_coordinator_t *coordinator,
                             uint16_t task_stack_depth_words,
                             UBaseType_t task_priority);
bool zigbee_coordinator_stop(zigbee_coordinator_t *coordinator);
bool zigbee_coordinator_send(zigbee_coordinator_t *coordinator,
                             uint16_t destination_address,
                             uint8_t destination_endpoint,
                             uint16_t cluster_id,
                             const uint8_t *data, uint8_t length);
bool zigbee_coordinator_permit_join(zigbee_coordinator_t *coordinator,
                                    uint8_t duration_seconds);
zigbee_state_t zigbee_coordinator_get_state(
    const zigbee_coordinator_t *coordinator);

#endif

#endif
