#include "frmewrk/frame.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static frame_t parse_wire(const uint8_t *wire, size_t wire_len)
{
    frame_parser_t parser;
    frame_t decoded;
    int result = 0;

    frame_parser_init(&parser);
    for (size_t i = 0u; i < wire_len; ++i) {
        result = frame_parser_feed(&parser, wire[i], &decoded);
    }
    assert(result == 1);
    return decoded;
}

static void test_crc_vector(void)
{
    static const uint8_t input[] = "123456789";
    assert(frame_crc16(input, sizeof(input) - 1u) == UINT16_C(0x29b1));
}

static void test_round_trip_and_payload_escaping(void)
{
    frame_t input = {
        .dst_addr = 0x12u,
        .src_addr = 0x34u,
        .seq = 0x56u,
        .payload_len = 6u,
        .payload = {0xa5u, 0x5au, 0xc0u, 0xdbu, 0x00u, 0xffu}
    };
    uint8_t wire[FRAME_MAX_WIRE_SIZE];
    const size_t wire_len = frame_encode(&input, wire, sizeof(wire));
    assert(wire_len > 0u);

    int saw_a5_escape = 0;
    int saw_5a_escape = 0;
    for (size_t i = 4u; i + 1u < wire_len; ++i) {
        if (wire[i] == FRAME_ESCAPE_BYTE && wire[i + 1u] == 0x85u) {
            saw_a5_escape = 1;
        }
        if (wire[i] == FRAME_ESCAPE_BYTE && wire[i + 1u] == 0x7au) {
            saw_5a_escape = 1;
        }
    }
    assert(saw_a5_escape && saw_5a_escape);

    const frame_t output = parse_wire(wire, wire_len);
    assert(output.dst_addr == input.dst_addr);
    assert(output.src_addr == input.src_addr);
    assert(output.seq == input.seq);
    assert(output.payload_len == input.payload_len);
    assert(memcmp(output.payload, input.payload, input.payload_len) == 0);
}

static void test_rejects_bad_crc_and_oversize_payload(void)
{
    frame_t input = {.dst_addr = 1u, .src_addr = 2u, .seq = 3u, .payload_len = 1u,
                     .payload = {0x42u}};
    uint8_t wire[FRAME_MAX_WIRE_SIZE];
    size_t wire_len = frame_encode(&input, wire, sizeof(wire));
    assert(wire_len > 0u);

    frame_parser_t parser;
    frame_t output;
    frame_parser_init(&parser);
    int result = 0;
    for (size_t i = 0u; i < wire_len; ++i) {
        uint8_t byte = wire[i];
        if (i == wire_len - 2u) {
            byte ^= 1u;
        }
        result = frame_parser_feed(&parser, byte, &output);
    }
    assert(result == -1);

    const uint8_t oversized[] = {
        0xa5u, 0x5au, 0xa5u, 0x5au,
        1u, 2u, 3u, (uint8_t)(APP_FRAME_MAX_PAYLOAD + 1u)
    };
    frame_parser_init(&parser);
    for (size_t i = 0u; i < sizeof(oversized); ++i) {
        result = frame_parser_feed(&parser, oversized[i], &output);
    }
    assert(result == -1);
}

static void test_capacity_and_length_validation(void)
{
    frame_t frame = {.dst_addr = 1u, .src_addr = 2u, .seq = 3u, .payload_len = 0u};
    uint8_t output[FRAME_MAX_WIRE_SIZE];
    assert(frame_encode(&frame, output, 1u) == 0u);
    frame.payload_len = (uint8_t)(APP_FRAME_MAX_PAYLOAD + 1u);
    assert(frame_encode(&frame, output, sizeof(output)) == 0u);
}

int main(void)
{
    test_crc_vector();
    test_round_trip_and_payload_escaping();
    test_rejects_bad_crc_and_oversize_payload();
    test_capacity_and_length_validation();
    puts("frame protocol tests passed");
    return 0;
}
