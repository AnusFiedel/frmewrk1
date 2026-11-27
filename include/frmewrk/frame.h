#ifndef FRMEWRK_FRAME_H
#define FRMEWRK_FRAME_H

#include <stddef.h>
#include <stdint.h>

#include "frmewrk/config.h"

#define FRAME_SYNC_WORD UINT32_C(0xa55aa55a)
#define FRAME_END_BYTE UINT8_C(0xc0)
#define FRAME_ESCAPE_BYTE UINT8_C(0xdb)
#define FRAME_MAX_WIRE_SIZE (4u + 2u * (4u + APP_FRAME_MAX_PAYLOAD + 2u) + 1u)

typedef struct {
    uint8_t dst_addr;
    uint8_t src_addr;
    uint8_t seq;
    uint8_t payload_len;
    uint8_t payload[APP_FRAME_MAX_PAYLOAD];
} frame_t;

typedef struct {
    uint8_t sync_match;
    uint8_t body[4u + APP_FRAME_MAX_PAYLOAD + 2u];
    size_t body_len;
    size_t expected_body_len;
    uint8_t in_frame;
    uint8_t escape_pending;
    uint8_t invalid;
} frame_parser_t;

void frame_parser_init(frame_parser_t *parser);
void frame_parser_reset(frame_parser_t *parser);

/*
 * Feed one wire byte. Returns 1 for a valid completed frame, 0 when more
 * bytes are needed, and -1 when a malformed frame was discarded.
 */
int frame_parser_feed(frame_parser_t *parser, uint8_t byte, frame_t *frame);

/* Returns the encoded byte count, or zero when arguments/frame are invalid. */
size_t frame_encode(const frame_t *frame, uint8_t *output, size_t output_capacity);

uint16_t frame_crc16(const uint8_t *data, size_t length);

#endif
