#include "frmewrk/adiscy.h"

#ifdef __ADISCY__

#include <stddef.h>

#define ADISCY_MAGIC UINT8_C(0xad)
#define ADISCY_VERSION UINT8_C(1)
#define ADISCY_HEADER_SIZE 3u
#define ADISCY_NONCE_SIZE 4u
#define ADISCY_DISCOVER_SIZE (ADISCY_HEADER_SIZE + ADISCY_NONCE_SIZE)
#define ADISCY_DEVICE_SIZE \
    (ADISCY_DISCOVER_SIZE + ADISCY_DEVICE_ID_SIZE + 1u)
#define ADISCY_RESULT_SIZE (ADISCY_DEVICE_SIZE + 1u)

static void encode_u32(uint32_t value, uint8_t *output)
{
    output[0] = (uint8_t)(value >> 24);
    output[1] = (uint8_t)(value >> 16);
    output[2] = (uint8_t)(value >> 8);
    output[3] = (uint8_t)value;
}

static uint32_t decode_u32(const uint8_t *input)
{
    return ((uint32_t)input[0] << 24) |
        ((uint32_t)input[1] << 16) |
        ((uint32_t)input[2] << 8) |
        (uint32_t)input[3];
}

static void encode_u64(uint64_t value, uint8_t *output)
{
    for (size_t index = 0u; index < ADISCY_DEVICE_ID_SIZE; ++index) {
        const uint32_t shift =
            (uint32_t)(ADISCY_DEVICE_ID_SIZE - 1u - index) * 8u;
        output[index] = (uint8_t)(value >> shift);
    }
}

static uint64_t decode_u64(const uint8_t *input)
{
    uint64_t value = 0u;
    for (size_t index = 0u; index < ADISCY_DEVICE_ID_SIZE; ++index) {
        value = (value << 8) | input[index];
    }
    return value;
}

bool adiscy_encode(frame_t *frame, uint8_t dst_addr, uint8_t src_addr,
                   uint8_t seq, const adiscy_message_t *message)
{
    if (frame == NULL || message == NULL) {
        return false;
    }

    size_t payload_size;
    switch (message->opcode) {
    case ADISCY_DISCOVER:
        if (dst_addr != ADISCY_BROADCAST_ADDRESS) {
            return false;
        }
        payload_size = ADISCY_DISCOVER_SIZE;
        break;
    case ADISCY_ANNOUNCE:
        if (message->address > ADISCY_UNASSIGNED_ADDRESS) {
            return false;
        }
        payload_size = ADISCY_DEVICE_SIZE;
        break;
    case ADISCY_ASSIGN:
        if (message->address > ADISCY_MAX_ASSIGNED_ADDRESS) {
            return false;
        }
        payload_size = ADISCY_DEVICE_SIZE;
        break;
    case ADISCY_ASSIGN_RESULT:
        if (message->address > (message->accepted
                ? ADISCY_MAX_ASSIGNED_ADDRESS : ADISCY_UNASSIGNED_ADDRESS)) {
            return false;
        }
        payload_size = ADISCY_RESULT_SIZE;
        break;
    default:
        return false;
    }
    if (payload_size > APP_FRAME_MAX_PAYLOAD) {
        return false;
    }

    frame_t encoded = {
        .dst_addr = dst_addr,
        .src_addr = src_addr,
        .seq = seq,
        .payload_len = (uint8_t)payload_size
    };
    encoded.payload[0] = ADISCY_MAGIC;
    encoded.payload[1] = ADISCY_VERSION;
    encoded.payload[2] = (uint8_t)message->opcode;
    encode_u32(message->transaction_id, &encoded.payload[ADISCY_HEADER_SIZE]);
    if (message->opcode != ADISCY_DISCOVER) {
        const size_t device_id_offset = ADISCY_DISCOVER_SIZE;
        encode_u64(message->device_id, &encoded.payload[device_id_offset]);
        encoded.payload[ADISCY_DEVICE_SIZE - 1u] = message->address;
    }
    if (message->opcode == ADISCY_ASSIGN_RESULT) {
        encoded.payload[ADISCY_RESULT_SIZE - 1u] =
            message->accepted ? 1u : 0u;
    }

    *frame = encoded;
    return true;
}

bool adiscy_decode(const frame_t *frame, adiscy_message_t *message)
{
    if (frame == NULL || message == NULL ||
        frame->payload_len > APP_FRAME_MAX_PAYLOAD ||
        frame->payload_len < ADISCY_HEADER_SIZE ||
        frame->payload[0] != ADISCY_MAGIC ||
        frame->payload[1] != ADISCY_VERSION) {
        return false;
    }

    adiscy_message_t decoded = {0};
    decoded.opcode = (adiscy_opcode_t)frame->payload[2];
    switch (decoded.opcode) {
    case ADISCY_DISCOVER:
        if (frame->payload_len != ADISCY_DISCOVER_SIZE) {
            return false;
        }
        break;
    case ADISCY_ANNOUNCE:
        if (frame->payload_len != ADISCY_DEVICE_SIZE ||
            frame->payload[ADISCY_DEVICE_SIZE - 1u] >
                ADISCY_UNASSIGNED_ADDRESS) {
            return false;
        }
        break;
    case ADISCY_ASSIGN:
        if (frame->payload_len != ADISCY_DEVICE_SIZE ||
            frame->payload[ADISCY_DEVICE_SIZE - 1u] >
                ADISCY_MAX_ASSIGNED_ADDRESS) {
            return false;
        }
        break;
    case ADISCY_ASSIGN_RESULT:
        if (frame->payload_len != ADISCY_RESULT_SIZE ||
            frame->payload[ADISCY_RESULT_SIZE - 1u] > 1u) {
            return false;
        }
        decoded.accepted =
            frame->payload[ADISCY_RESULT_SIZE - 1u] != 0u;
        if (decoded.accepted &&
            frame->payload[ADISCY_DEVICE_SIZE - 1u] >
                ADISCY_MAX_ASSIGNED_ADDRESS) {
            return false;
        }
        if (!decoded.accepted &&
            frame->payload[ADISCY_DEVICE_SIZE - 1u] >
                ADISCY_UNASSIGNED_ADDRESS) {
            return false;
        }
        break;
    default:
        return false;
    }

    decoded.transaction_id =
        decode_u32(&frame->payload[ADISCY_HEADER_SIZE]);
    if (decoded.opcode != ADISCY_DISCOVER) {
        decoded.device_id = decode_u64(&frame->payload[ADISCY_DISCOVER_SIZE]);
        decoded.address = frame->payload[ADISCY_DEVICE_SIZE - 1u];
    }
    *message = decoded;
    return true;
}

#endif
