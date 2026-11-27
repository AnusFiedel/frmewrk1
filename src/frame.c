#include "frmewrk/frame.h"

#include <string.h>

#define FRAME_SYNC_SIZE 4u
#define FRAME_HEADER_SIZE 4u
#define FRAME_CRC_SIZE 2u

static const uint8_t sync_bytes[FRAME_SYNC_SIZE] = {0xa5u, 0x5au, 0xa5u, 0x5au};

uint16_t frame_crc16(const uint8_t *data, size_t length)
{
    uint16_t crc = UINT16_C(0xffff);

    if (data == NULL && length != 0u) {
        return 0u;
    }

    for (size_t i = 0u; i < length; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            crc = (crc & UINT16_C(0x8000)) != 0u
                ? (uint16_t)((crc << 1) ^ UINT16_C(0x1021))
                : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static int emit_escaped(uint8_t byte, int escape_payload_byte,
                        uint8_t *output, size_t capacity, size_t *written)
{
    uint8_t escaped = 0u;
    int must_escape = 1;

    if (byte == FRAME_END_BYTE) {
        escaped = 0xdcu;
    } else if (byte == FRAME_ESCAPE_BYTE) {
        escaped = 0xddu;
    } else if (escape_payload_byte && byte == 0xa5u) {
        escaped = 0x85u;
    } else if (escape_payload_byte && byte == 0x5au) {
        escaped = 0x7au;
    } else {
        must_escape = 0;
    }

    if (must_escape) {
        if (capacity - *written < 2u) {
            return 0;
        }
        output[(*written)++] = FRAME_ESCAPE_BYTE;
        output[(*written)++] = escaped;
    } else {
        if (*written == capacity) {
            return 0;
        }
        output[(*written)++] = byte;
    }
    return 1;
}

size_t frame_encode(const frame_t *frame, uint8_t *output, size_t output_capacity)
{
    uint8_t body[FRAME_HEADER_SIZE + APP_FRAME_MAX_PAYLOAD + FRAME_CRC_SIZE];
    size_t body_len;
    size_t written = 0u;
    uint16_t crc;

    if (frame == NULL || output == NULL ||
        frame->payload_len > APP_FRAME_MAX_PAYLOAD ||
        output_capacity < FRAME_SYNC_SIZE + 1u) {
        return 0u;
    }

    body[0] = frame->dst_addr;
    body[1] = frame->src_addr;
    body[2] = frame->seq;
    body[3] = frame->payload_len;
    if (frame->payload_len != 0u) {
        memcpy(&body[FRAME_HEADER_SIZE], frame->payload, frame->payload_len);
    }

    crc = frame_crc16(body, FRAME_HEADER_SIZE + frame->payload_len);
    body[FRAME_HEADER_SIZE + frame->payload_len] = (uint8_t)(crc >> 8);
    body[FRAME_HEADER_SIZE + frame->payload_len + 1u] = (uint8_t)crc;
    body_len = FRAME_HEADER_SIZE + frame->payload_len + FRAME_CRC_SIZE;

    if (output_capacity < FRAME_SYNC_SIZE) {
        return 0u;
    }
    memcpy(output, sync_bytes, FRAME_SYNC_SIZE);
    written = FRAME_SYNC_SIZE;

    for (size_t i = 0u; i < body_len; ++i) {
        const int in_payload = i >= FRAME_HEADER_SIZE &&
            i < FRAME_HEADER_SIZE + frame->payload_len;
        if (!emit_escaped(body[i], in_payload, output, output_capacity, &written)) {
            return 0u;
        }
    }
    if (written == output_capacity) {
        return 0u;
    }
    output[written++] = FRAME_END_BYTE;
    return written;
}

void frame_parser_reset(frame_parser_t *parser)
{
    if (parser == NULL) {
        return;
    }
    parser->sync_match = 0u;
    parser->body_len = 0u;
    parser->expected_body_len = 0u;
    parser->in_frame = 0u;
    parser->escape_pending = 0u;
    parser->invalid = 0u;
}

void frame_parser_init(frame_parser_t *parser)
{
    frame_parser_reset(parser);
}

static int append_body_byte(frame_parser_t *parser, uint8_t byte)
{
    if (parser->body_len >= sizeof(parser->body)) {
        parser->invalid = 1u;
        return 0;
    }

    parser->body[parser->body_len++] = byte;
    if (parser->body_len == FRAME_HEADER_SIZE) {
        const uint8_t payload_len = parser->body[3];
        if (payload_len > APP_FRAME_MAX_PAYLOAD) {
            parser->invalid = 1u;
            return 0;
        }
        parser->expected_body_len =
            FRAME_HEADER_SIZE + payload_len + FRAME_CRC_SIZE;
    }
    if (parser->expected_body_len != 0u &&
        parser->body_len > parser->expected_body_len) {
        parser->invalid = 1u;
        return 0;
    }
    return 1;
}

static int decode_escape(frame_parser_t *parser, uint8_t byte, uint8_t *decoded)
{
    const int in_payload = parser->body_len >= FRAME_HEADER_SIZE &&
        parser->body_len < FRAME_HEADER_SIZE + parser->body[3];

    switch (byte) {
    case 0xdcu:
        *decoded = FRAME_END_BYTE;
        return 1;
    case 0xddu:
        *decoded = FRAME_ESCAPE_BYTE;
        return 1;
    case 0x85u:
        if (in_payload) {
            *decoded = 0xa5u;
            return 1;
        }
        break;
    case 0x7au:
        if (in_payload) {
            *decoded = 0x5au;
            return 1;
        }
        break;
    default:
        break;
    }
    return 0;
}

int frame_parser_feed(frame_parser_t *parser, uint8_t byte, frame_t *frame)
{
    uint8_t decoded;

    if (parser == NULL || frame == NULL) {
        return -1;
    }

    if (!parser->in_frame) {
        if (byte == sync_bytes[parser->sync_match]) {
            ++parser->sync_match;
            if (parser->sync_match == FRAME_SYNC_SIZE) {
                parser->in_frame = 1u;
                parser->sync_match = 0u;
                parser->body_len = 0u;
                parser->expected_body_len = 0u;
                parser->escape_pending = 0u;
                parser->invalid = 0u;
            }
        } else {
            parser->sync_match = byte == sync_bytes[0] ? 1u : 0u;
        }
        return 0;
    }

    if (parser->escape_pending) {
        parser->escape_pending = 0u;
        if (!decode_escape(parser, byte, &decoded) ||
            !append_body_byte(parser, decoded)) {
            frame_parser_reset(parser);
            return -1;
        }
        return 0;
    }

    if (byte == FRAME_ESCAPE_BYTE) {
        parser->escape_pending = 1u;
        return 0;
    }
    if (byte == FRAME_END_BYTE) {
        if (parser->expected_body_len == 0u ||
            parser->body_len != parser->expected_body_len) {
            frame_parser_reset(parser);
            return -1;
        }

        const uint8_t payload_len = parser->body[3];
        const size_t crc_offset = FRAME_HEADER_SIZE + payload_len;
        const uint16_t received_crc =
            (uint16_t)((uint16_t)parser->body[crc_offset] << 8) |
            parser->body[crc_offset + 1u];
        const uint16_t expected_crc = frame_crc16(parser->body, crc_offset);
        if (received_crc != expected_crc) {
            frame_parser_reset(parser);
            return -1;
        }

        frame->dst_addr = parser->body[0];
        frame->src_addr = parser->body[1];
        frame->seq = parser->body[2];
        frame->payload_len = payload_len;
        if (payload_len != 0u) {
            memcpy(frame->payload, &parser->body[FRAME_HEADER_SIZE], payload_len);
        }
        frame_parser_reset(parser);
        return 1;
    }

    const int in_payload = parser->body_len >= FRAME_HEADER_SIZE &&
        parser->body_len < FRAME_HEADER_SIZE + parser->body[3];
    if (in_payload && (byte == 0xa5u || byte == 0x5au)) {
        frame_parser_reset(parser);
        return -1;
    }
    if (!append_body_byte(parser, byte)) {
        frame_parser_reset(parser);
        return -1;
    }
    return 0;
}
