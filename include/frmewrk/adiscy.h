#ifndef FRMEWRK_ADISCY_H
#define FRMEWRK_ADISCY_H

#include "frmewrk/config.h"

#ifdef __ADISCY__

#include "frmewrk/frame.h"

#include <stdbool.h>
#include <stdint.h>

#define ADISCY_BROADCAST_ADDRESS UINT8_C(0xff)
#define ADISCY_UNASSIGNED_ADDRESS UINT8_C(0xfe)
#define ADISCY_MAX_ASSIGNED_ADDRESS UINT8_C(0xfd)
#define ADISCY_DEVICE_ID_SIZE 8u

typedef enum {
    ADISCY_DISCOVER = 1,
    ADISCY_ANNOUNCE = 2,
    ADISCY_ASSIGN = 3,
    ADISCY_ASSIGN_RESULT = 4
} adiscy_opcode_t;

typedef struct {
    adiscy_opcode_t opcode;
    uint32_t transaction_id;
    uint64_t device_id;
    uint8_t address;
    bool accepted;
} adiscy_message_t;

bool adiscy_encode(frame_t *frame, uint8_t dst_addr, uint8_t src_addr,
                   uint8_t seq, const adiscy_message_t *message);
bool adiscy_decode(const frame_t *frame, adiscy_message_t *message);

#endif

#endif
