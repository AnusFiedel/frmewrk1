#include "frmewrk/zigbee.h"

#ifdef __ZIGBEE__

#include <string.h>

#define ZNP_CMD0_AREQ 0x40u
#define ZNP_CMD0_SREQ 0x20u
#define ZNP_CMD0_SRSP 0x60u
#define ZNP_CMD0_SUBSYSTEM_ZB 0x06u
#define ZNP_CMD0_SUBSYSTEM_AF 0x04u
#define ZNP_CMD0_SUBSYSTEM_ZDO 0x05u

#define ZNP_CMD_ZB_WRITE_CONFIGURATION 0x05u
#define ZNP_CMD_AF_REGISTER 0x00u
#define ZNP_CMD_AF_DATA_REQUEST 0x01u
#define ZNP_CMD_AF_DATA_CONFIRM 0x80u
#define ZNP_CMD_AF_INCOMING_MESSAGE 0x81u
#define ZNP_CMD_ZDO_STARTUP_FROM_APP 0x40u
#define ZNP_CMD_ZDO_STATE_CHANGE 0xc0u
#define ZNP_CMD_ZDO_MGMT_PERMIT_JOIN_REQUEST 0x36u

#define ZNP_NV_LOGICAL_TYPE 0x87u
#define ZNP_NV_PAN_ID 0x83u
#define ZNP_NV_CHANNEL_LIST 0x84u

#define ZNP_COORDINATOR_LOGICAL_TYPE 0u
#define ZNP_COORDINATOR_STARTED_STATE 0x09u
#define ZNP_AF_INCOMING_HEADER_LENGTH 17u
#define ZIGBEE_MAX_CHANNEL_MASK 0x07fff800u
#define ZIGBEE_DEFAULT_RADIUS 30u

typedef enum {
    ZIGBEE_STAGE_NONE = 0,
    ZIGBEE_STAGE_LOGICAL_TYPE,
    ZIGBEE_STAGE_PAN_ID,
    ZIGBEE_STAGE_CHANNEL_LIST,
    ZIGBEE_STAGE_AF_REGISTER,
    ZIGBEE_STAGE_STARTUP
} zigbee_command_stage_t;

static void set_state(zigbee_coordinator_t *coordinator,
                      zigbee_state_t state)
{
    coordinator->state = state;
    if (coordinator->state_callback != NULL) {
        coordinator->state_callback(coordinator->callback_context, state);
    }
}

static bool send_znp_command(zigbee_coordinator_t *coordinator,
                             uint8_t subsystem, uint8_t command,
                             const uint8_t *data, uint8_t length)
{
    return cc2531_znp_send_command(
        coordinator->transport,
        (uint8_t)(ZNP_CMD0_SREQ | subsystem), command, data, length);
}

static void fail_coordinator(zigbee_coordinator_t *coordinator)
{
    coordinator->command_stage = ZIGBEE_STAGE_NONE;
    set_state(coordinator, ZIGBEE_STATE_ERROR);
}

static bool send_configuration(zigbee_coordinator_t *coordinator,
                               uint8_t stage)
{
    uint8_t data[6];
    uint8_t length;

    switch (stage) {
    case ZIGBEE_STAGE_LOGICAL_TYPE:
        data[0] = ZNP_NV_LOGICAL_TYPE;
        data[1] = 1u;
        data[2] = ZNP_COORDINATOR_LOGICAL_TYPE;
        length = 3u;
        break;
    case ZIGBEE_STAGE_PAN_ID:
        data[0] = ZNP_NV_PAN_ID;
        data[1] = 2u;
        data[2] = (uint8_t)coordinator->pan_id;
        data[3] = (uint8_t)(coordinator->pan_id >> 8u);
        length = 4u;
        break;
    case ZIGBEE_STAGE_CHANNEL_LIST:
        data[0] = ZNP_NV_CHANNEL_LIST;
        data[1] = 4u;
        data[2] = (uint8_t)coordinator->channel_mask;
        data[3] = (uint8_t)(coordinator->channel_mask >> 8u);
        data[4] = (uint8_t)(coordinator->channel_mask >> 16u);
        data[5] = (uint8_t)(coordinator->channel_mask >> 24u);
        length = 6u;
        break;
    default:
        return false;
    }

    coordinator->command_stage = stage;
    return send_znp_command(coordinator, ZNP_CMD0_SUBSYSTEM_ZB,
                            ZNP_CMD_ZB_WRITE_CONFIGURATION, data, length);
}

static bool send_endpoint_registration(zigbee_coordinator_t *coordinator)
{
    uint8_t data[CC2531_ZNP_MAX_DATA_LENGTH];
    size_t index = 0u;
    data[index++] = coordinator->endpoint;
    data[index++] = (uint8_t)coordinator->profile_id;
    data[index++] = (uint8_t)(coordinator->profile_id >> 8u);
    data[index++] = (uint8_t)coordinator->device_id;
    data[index++] = (uint8_t)(coordinator->device_id >> 8u);
    data[index++] = coordinator->device_version;
    data[index++] = 0u;
    data[index++] = coordinator->input_cluster_count;
    for (uint8_t cluster = 0u;
         cluster < coordinator->input_cluster_count; ++cluster) {
        data[index++] = (uint8_t)coordinator->input_clusters[cluster];
        data[index++] =
            (uint8_t)(coordinator->input_clusters[cluster] >> 8u);
    }
    data[index++] = coordinator->output_cluster_count;
    for (uint8_t cluster = 0u;
         cluster < coordinator->output_cluster_count; ++cluster) {
        data[index++] = (uint8_t)coordinator->output_clusters[cluster];
        data[index++] =
            (uint8_t)(coordinator->output_clusters[cluster] >> 8u);
    }

    coordinator->command_stage = ZIGBEE_STAGE_AF_REGISTER;
    return send_znp_command(coordinator, ZNP_CMD0_SUBSYSTEM_AF,
                            ZNP_CMD_AF_REGISTER, data, (uint8_t)index);
}

static bool send_network_start(zigbee_coordinator_t *coordinator)
{
    const uint8_t data[] = {
        (uint8_t)coordinator->startup_delay_ms,
        (uint8_t)(coordinator->startup_delay_ms >> 8u)
    };
    coordinator->command_stage = ZIGBEE_STAGE_STARTUP;
    set_state(coordinator, ZIGBEE_STATE_STARTING_NETWORK);
    return send_znp_command(coordinator, ZNP_CMD0_SUBSYSTEM_ZDO,
                            ZNP_CMD_ZDO_STARTUP_FROM_APP, data, sizeof(data));
}

static void handle_command_response(zigbee_coordinator_t *coordinator,
                                    const cc2531_znp_frame_t *frame)
{
    uint8_t expected_cmd0;
    uint8_t expected_cmd1;
    switch (coordinator->command_stage) {
    case ZIGBEE_STAGE_LOGICAL_TYPE:
    case ZIGBEE_STAGE_PAN_ID:
    case ZIGBEE_STAGE_CHANNEL_LIST:
        expected_cmd0 = ZNP_CMD0_SRSP | ZNP_CMD0_SUBSYSTEM_ZB;
        expected_cmd1 = ZNP_CMD_ZB_WRITE_CONFIGURATION;
        break;
    case ZIGBEE_STAGE_AF_REGISTER:
        expected_cmd0 = ZNP_CMD0_SRSP | ZNP_CMD0_SUBSYSTEM_AF;
        expected_cmd1 = ZNP_CMD_AF_REGISTER;
        break;
    case ZIGBEE_STAGE_STARTUP:
        expected_cmd0 = ZNP_CMD0_SRSP | ZNP_CMD0_SUBSYSTEM_ZDO;
        expected_cmd1 = ZNP_CMD_ZDO_STARTUP_FROM_APP;
        break;
    case ZIGBEE_STAGE_NONE:
    default:
        return;
    }

    if (frame->cmd0 != expected_cmd0 || frame->cmd1 != expected_cmd1) {
        return;
    }
    if (frame->length == 0u || frame->data[0] != 0u) {
        fail_coordinator(coordinator);
        return;
    }

    switch (coordinator->command_stage) {
    case ZIGBEE_STAGE_LOGICAL_TYPE:
        if (!send_configuration(coordinator, ZIGBEE_STAGE_PAN_ID)) {
            fail_coordinator(coordinator);
        }
        break;
    case ZIGBEE_STAGE_PAN_ID:
        if (!send_configuration(coordinator, ZIGBEE_STAGE_CHANNEL_LIST)) {
            fail_coordinator(coordinator);
        }
        break;
    case ZIGBEE_STAGE_CHANNEL_LIST:
        set_state(coordinator, ZIGBEE_STATE_REGISTERING_ENDPOINT);
        if (!send_endpoint_registration(coordinator)) {
            fail_coordinator(coordinator);
        }
        break;
    case ZIGBEE_STAGE_AF_REGISTER:
        if (!send_network_start(coordinator)) {
            fail_coordinator(coordinator);
        }
        break;
    case ZIGBEE_STAGE_STARTUP:
        coordinator->command_stage = ZIGBEE_STAGE_NONE;
        break;
    case ZIGBEE_STAGE_NONE:
    default:
        break;
    }
}

static void handle_incoming_message(zigbee_coordinator_t *coordinator,
                                    const cc2531_znp_frame_t *frame)
{
    if (frame->length < ZNP_AF_INCOMING_HEADER_LENGTH) {
        return;
    }
    const uint8_t data_length = frame->data[16];
    if ((uint16_t)ZNP_AF_INCOMING_HEADER_LENGTH + data_length >
        frame->length) {
        return;
    }

    zigbee_message_info_t info = {
        .source_address =
            (uint16_t)frame->data[4] | ((uint16_t)frame->data[5] << 8u),
        .cluster_id =
            (uint16_t)frame->data[2] | ((uint16_t)frame->data[3] << 8u),
        .source_endpoint = frame->data[6],
        .destination_endpoint = frame->data[7],
        .was_broadcast = frame->data[8] != 0u,
        .link_quality = frame->data[9],
        .security_used = frame->data[10] != 0u
    };
    if (coordinator->message_callback != NULL) {
        coordinator->message_callback(coordinator->callback_context, &info,
                                      &frame->data[17], data_length);
    }
}

static void handle_packet(void *context, const cc2531_znp_frame_t *frame)
{
    zigbee_coordinator_t *coordinator = context;
    if (coordinator == NULL || !coordinator->started || frame == NULL) {
        return;
    }

    if (frame->cmd0 == (ZNP_CMD0_SRSP | ZNP_CMD0_SUBSYSTEM_ZB) ||
        frame->cmd0 == (ZNP_CMD0_SRSP | ZNP_CMD0_SUBSYSTEM_AF) ||
        frame->cmd0 == (ZNP_CMD0_SRSP | ZNP_CMD0_SUBSYSTEM_ZDO)) {
        handle_command_response(coordinator, frame);
        return;
    }

    if (frame->cmd0 == (ZNP_CMD0_AREQ | ZNP_CMD0_SUBSYSTEM_ZDO) &&
        frame->cmd1 == ZNP_CMD_ZDO_STATE_CHANGE &&
        frame->length >= 1u) {
        if (frame->data[0] == ZNP_COORDINATOR_STARTED_STATE) {
            coordinator->command_stage = ZIGBEE_STAGE_NONE;
            set_state(coordinator, ZIGBEE_STATE_NETWORK_STARTED);
        }
        return;
    }

    if (frame->cmd0 == (ZNP_CMD0_AREQ | ZNP_CMD0_SUBSYSTEM_AF)) {
        if (frame->cmd1 == ZNP_CMD_AF_INCOMING_MESSAGE) {
            handle_incoming_message(coordinator, frame);
        } else if (frame->cmd1 == ZNP_CMD_AF_DATA_CONFIRM &&
                   frame->length >= 3u &&
                   coordinator->send_confirm_callback != NULL) {
            coordinator->send_confirm_callback(
                coordinator->callback_context, frame->data[0],
                frame->data[2]);
        }
    }
}

bool zigbee_coordinator_init(
    zigbee_coordinator_t *coordinator, cc2531_znp_t *transport,
    const zigbee_coordinator_config_t *config,
    zigbee_state_callback_t state_callback,
    zigbee_message_callback_t message_callback,
    zigbee_send_confirm_callback_t send_confirm_callback,
    void *callback_context)
{
    if (coordinator == NULL || transport == NULL || config == NULL ||
        !transport->initialized || config->endpoint == 0u ||
        config->pan_id == 0xffffu || config->channel_mask == 0u ||
        (config->channel_mask & ~ZIGBEE_MAX_CHANNEL_MASK) != 0u ||
        config->input_cluster_count > ZIGBEE_MAX_CLUSTERS ||
        config->output_cluster_count > ZIGBEE_MAX_CLUSTERS ||
        (config->input_cluster_count != 0u &&
         config->input_clusters == NULL) ||
        (config->output_cluster_count != 0u &&
         config->output_clusters == NULL)) {
        return false;
    }

    *coordinator = (zigbee_coordinator_t) {
        .transport = transport,
        .state_callback = state_callback,
        .message_callback = message_callback,
        .send_confirm_callback = send_confirm_callback,
        .callback_context = callback_context,
        .state = ZIGBEE_STATE_STOPPED,
        .pan_id = config->pan_id,
        .startup_delay_ms = config->startup_delay_ms,
        .channel_mask = config->channel_mask,
        .profile_id = config->profile_id,
        .device_id = config->device_id,
        .device_version = config->device_version,
        .endpoint = config->endpoint,
        .input_cluster_count = config->input_cluster_count,
        .output_cluster_count = config->output_cluster_count,
        .initialized = true
    };
    if (config->input_cluster_count != 0u) {
        memcpy(coordinator->input_clusters, config->input_clusters,
               (size_t)config->input_cluster_count *
                   sizeof(coordinator->input_clusters[0]));
    }
    if (config->output_cluster_count != 0u) {
        memcpy(coordinator->output_clusters, config->output_clusters,
               (size_t)config->output_cluster_count *
                   sizeof(coordinator->output_clusters[0]));
    }
    return true;
}

bool zigbee_coordinator_start(zigbee_coordinator_t *coordinator,
                             uint16_t task_stack_depth_words,
                             UBaseType_t task_priority)
{
    if (coordinator == NULL || !coordinator->initialized ||
        coordinator->started || task_stack_depth_words == 0u) {
        return false;
    }

    if (!cc2531_znp_start_task(coordinator->transport,
                               task_stack_depth_words, task_priority,
                               handle_packet, coordinator)) {
        return false;
    }
    coordinator->started = true;
    set_state(coordinator, ZIGBEE_STATE_CONFIGURING);
    if (!send_configuration(coordinator, ZIGBEE_STAGE_LOGICAL_TYPE)) {
        fail_coordinator(coordinator);
        (void)cc2531_znp_stop_task(coordinator->transport);
        coordinator->started = false;
        return false;
    }
    return true;
}

bool zigbee_coordinator_stop(zigbee_coordinator_t *coordinator)
{
    if (coordinator == NULL || !coordinator->initialized) {
        return false;
    }
    if (!coordinator->started) {
        return true;
    }

    coordinator->started = false;
    if (!cc2531_znp_stop_task(coordinator->transport)) {
        coordinator->started = true;
        return false;
    }
    coordinator->command_stage = ZIGBEE_STAGE_NONE;
    set_state(coordinator, ZIGBEE_STATE_STOPPED);
    return true;
}

bool zigbee_coordinator_send(zigbee_coordinator_t *coordinator,
                             uint16_t destination_address,
                             uint8_t destination_endpoint,
                             uint16_t cluster_id,
                             const uint8_t *data, uint8_t length)
{
    if (coordinator == NULL || !coordinator->initialized ||
        !coordinator->started ||
        coordinator->state != ZIGBEE_STATE_NETWORK_STARTED ||
        destination_endpoint == 0u || length > ZIGBEE_MAX_PAYLOAD ||
        (length != 0u && data == NULL)) {
        return false;
    }

    uint8_t command[ZIGBEE_MAX_PAYLOAD + 10u];
    taskENTER_CRITICAL();
    const uint8_t transaction_id = coordinator->next_transaction_id++;
    taskEXIT_CRITICAL();
    command[0] = (uint8_t)destination_address;
    command[1] = (uint8_t)(destination_address >> 8u);
    command[2] = destination_endpoint;
    command[3] = coordinator->endpoint;
    command[4] = (uint8_t)cluster_id;
    command[5] = (uint8_t)(cluster_id >> 8u);
    command[6] = transaction_id;
    command[7] = 0u;
    command[8] = ZIGBEE_DEFAULT_RADIUS;
    command[9] = length;
    if (length != 0u) {
        memcpy(&command[10], data, length);
    }
    return send_znp_command(coordinator, ZNP_CMD0_SUBSYSTEM_AF,
                            ZNP_CMD_AF_DATA_REQUEST, command,
                            (uint8_t)(10u + length));
}

bool zigbee_coordinator_permit_join(zigbee_coordinator_t *coordinator,
                                    uint8_t duration_seconds)
{
    if (coordinator == NULL || !coordinator->initialized ||
        !coordinator->started ||
        coordinator->state != ZIGBEE_STATE_NETWORK_STARTED) {
        return false;
    }

    const uint8_t command[] = {0x00u, 0x00u, duration_seconds, 0x01u};
    return send_znp_command(
        coordinator, ZNP_CMD0_SUBSYSTEM_ZDO,
        ZNP_CMD_ZDO_MGMT_PERMIT_JOIN_REQUEST, command, sizeof(command));
}

zigbee_state_t zigbee_coordinator_get_state(
    const zigbee_coordinator_t *coordinator)
{
    return coordinator == NULL || !coordinator->initialized ?
        ZIGBEE_STATE_STOPPED : coordinator->state;
}

#endif
