#include "frmewrk/cc2531_znp_protocol.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void test_encode_and_decode(void)
{
    const uint8_t data[] = {0x01u, 0xfeu, 0x7fu};
    uint8_t wire[CC2531_ZNP_MAX_FRAME_LENGTH];
    const size_t wire_length = cc2531_znp_encode(
        0x21u, 0x42u, data, sizeof(data), wire, sizeof(wire));
    assert(wire_length == sizeof(data) + 5u);
    assert(wire[0] == 0xfeu);

    cc2531_znp_parser_t parser = {0};
    cc2531_znp_frame_t frame = {0};
    cc2531_znp_parse_status_t status = CC2531_ZNP_NO_FRAME;
    for (size_t index = 0u; index < wire_length; ++index) {
        status = cc2531_znp_parser_feed(&parser, wire[index], &frame);
    }
    assert(status == CC2531_ZNP_FRAME_READY);
    assert(frame.cmd0 == 0x21u);
    assert(frame.cmd1 == 0x42u);
    assert(frame.length == sizeof(data));
    assert(memcmp(frame.data, data, sizeof(data)) == 0);
}

static void test_bad_fcs_and_resynchronization(void)
{
    uint8_t wire[CC2531_ZNP_MAX_FRAME_LENGTH];
    const size_t wire_length = cc2531_znp_encode(
        0x01u, 0x02u, NULL, 0u, wire, sizeof(wire));
    assert(wire_length == 5u);

    cc2531_znp_parser_t parser = {0};
    cc2531_znp_frame_t frame = {0};
    for (size_t index = 0u; index + 1u < wire_length; ++index) {
        (void)cc2531_znp_parser_feed(&parser, wire[index], &frame);
    }
    assert(cc2531_znp_parser_feed(&parser, 0xfeu, &frame) ==
           CC2531_ZNP_FRAME_INVALID);

    for (size_t index = 1u; index < wire_length; ++index) {
        assert(cc2531_znp_parser_feed(&parser, wire[index], &frame) ==
               (index + 1u == wire_length ? CC2531_ZNP_FRAME_READY :
                                            CC2531_ZNP_NO_FRAME));
    }
}

static void test_encode_rejects_bad_arguments(void)
{
    uint8_t wire[CC2531_ZNP_MAX_FRAME_LENGTH];
    const uint8_t data = 1u;
    assert(cc2531_znp_encode(0u, 0u, NULL, 1u, wire, sizeof(wire)) == 0u);
    assert(cc2531_znp_encode(0u, 0u, &data, 1u, wire, 5u) == 0u);
    assert(cc2531_znp_encode(0u, 0u, NULL, 0u, NULL, 0u) == 0u);
}

int main(void)
{
    test_encode_and_decode();
    test_bad_fcs_and_resynchronization();
    test_encode_rejects_bad_arguments();
    return 0;
}
