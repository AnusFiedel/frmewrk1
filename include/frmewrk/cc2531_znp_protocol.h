#ifndef FRMEWRK_CC2531_ZNP_PROTOCOL_H
#define FRMEWRK_CC2531_ZNP_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#define CC2531_ZNP_MAX_DATA_LENGTH 250u
#define CC2531_ZNP_MAX_FRAME_LENGTH (CC2531_ZNP_MAX_DATA_LENGTH + 5u)

typedef struct {
    uint8_t cmd0;
    uint8_t cmd1;
    uint8_t length;
    uint8_t data[CC2531_ZNP_MAX_DATA_LENGTH];
} cc2531_znp_frame_t;

typedef struct {
    uint8_t bytes[CC2531_ZNP_MAX_FRAME_LENGTH];
    uint16_t frame_length;
    uint16_t expected_frame_length;
} cc2531_znp_parser_t;

typedef enum {
    CC2531_ZNP_NO_FRAME = 0,
    CC2531_ZNP_FRAME_READY,
    CC2531_ZNP_FRAME_INVALID
} cc2531_znp_parse_status_t;

size_t cc2531_znp_encode(uint8_t cmd0, uint8_t cmd1, const uint8_t *data,
                         uint8_t data_length, uint8_t *output,
                         size_t output_capacity);
cc2531_znp_parse_status_t cc2531_znp_parser_feed(
    cc2531_znp_parser_t *parser, uint8_t byte, cc2531_znp_frame_t *frame);

#endif
