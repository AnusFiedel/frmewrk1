#include "frmewrk/cc2531_znp_protocol.h"

#include <string.h>

#define CC2531_ZNP_SOF 0xfeu

size_t cc2531_znp_encode(uint8_t cmd0, uint8_t cmd1, const uint8_t *data,
                         uint8_t data_length, uint8_t *output,
                         size_t output_capacity)
{
    const size_t frame_length = (size_t)data_length + 5u;
    if (output == NULL || data_length > CC2531_ZNP_MAX_DATA_LENGTH ||
        (data_length != 0u && data == NULL) ||
        output_capacity < frame_length) {
        return 0u;
    }

    output[0] = CC2531_ZNP_SOF;
    output[1] = data_length;
    output[2] = cmd0;
    output[3] = cmd1;
    if (data_length != 0u) {
        memcpy(&output[4], data, data_length);
    }

    uint8_t fcs = data_length ^ cmd0 ^ cmd1;
    for (size_t index = 0u; index < data_length; ++index) {
        fcs ^= data[index];
    }
    output[4u + data_length] = fcs;
    return frame_length;
}

static void reset_parser(cc2531_znp_parser_t *parser, uint8_t next_byte)
{
    parser->frame_length = next_byte == CC2531_ZNP_SOF ? 1u : 0u;
    parser->expected_frame_length = 0u;
    if (parser->frame_length != 0u) {
        parser->bytes[0] = next_byte;
    }
}

cc2531_znp_parse_status_t cc2531_znp_parser_feed(
    cc2531_znp_parser_t *parser, uint8_t byte, cc2531_znp_frame_t *frame)
{
    if (parser == NULL || frame == NULL) {
        return CC2531_ZNP_FRAME_INVALID;
    }
    if (parser->frame_length == 0u) {
        if (byte == CC2531_ZNP_SOF) {
            parser->bytes[0] = byte;
            parser->frame_length = 1u;
        }
        return CC2531_ZNP_NO_FRAME;
    }
    if (parser->frame_length >= sizeof(parser->bytes)) {
        reset_parser(parser, byte);
        return CC2531_ZNP_FRAME_INVALID;
    }

    parser->bytes[parser->frame_length++] = byte;
    if (parser->frame_length == 2u) {
        if (parser->bytes[1] > CC2531_ZNP_MAX_DATA_LENGTH) {
            reset_parser(parser, byte);
            return CC2531_ZNP_FRAME_INVALID;
        }
        parser->expected_frame_length =
            (uint16_t)parser->bytes[1] + 5u;
    }
    if (parser->expected_frame_length == 0u ||
        parser->frame_length < parser->expected_frame_length) {
        return CC2531_ZNP_NO_FRAME;
    }

    uint8_t fcs = 0u;
    for (uint16_t index = 1u;
         index < parser->expected_frame_length - 1u; ++index) {
        fcs ^= parser->bytes[index];
    }
    if (fcs != parser->bytes[parser->expected_frame_length - 1u]) {
        reset_parser(parser, byte);
        return CC2531_ZNP_FRAME_INVALID;
    }

    frame->cmd0 = parser->bytes[2];
    frame->cmd1 = parser->bytes[3];
    frame->length = parser->bytes[1];
    if (frame->length != 0u) {
        memcpy(frame->data, &parser->bytes[4], frame->length);
    }
    parser->frame_length = 0u;
    parser->expected_frame_length = 0u;
    return CC2531_ZNP_FRAME_READY;
}

