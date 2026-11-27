#include "frmewrk/adiscy.h"

#include <assert.h>
#include <string.h>

#ifdef __ADISCY__

static void test_discover_round_trip(void)
{
    const adiscy_message_t request = {
        .opcode = ADISCY_DISCOVER,
        .transaction_id = UINT32_C(0x12345678)
    };
    frame_t frame;
    adiscy_message_t decoded;

    assert(adiscy_encode(&frame, ADISCY_BROADCAST_ADDRESS, 0x10u, 9u,
                         &request));
    assert(frame.dst_addr == ADISCY_BROADCAST_ADDRESS);
    assert(frame.src_addr == 0x10u);
    assert(frame.seq == 9u);
    assert(adiscy_decode(&frame, &decoded));
    assert(decoded.opcode == ADISCY_DISCOVER);
    assert(decoded.transaction_id == request.transaction_id);
}

static void test_assign_result_round_trip(void)
{
    const adiscy_message_t result = {
        .opcode = ADISCY_ASSIGN_RESULT,
        .transaction_id = UINT32_C(0x89abcdef),
        .device_id = UINT64_C(0x0123456789abcdef),
        .address = 0x42u,
        .accepted = true
    };
    frame_t frame;
    adiscy_message_t decoded;

    assert(adiscy_encode(&frame, 0x10u, 0x42u, 3u, &result));
    assert(adiscy_decode(&frame, &decoded));
    assert(decoded.opcode == result.opcode);
    assert(decoded.transaction_id == result.transaction_id);
    assert(decoded.device_id == result.device_id);
    assert(decoded.address == result.address);
    assert(decoded.accepted);
}

static void test_announce_round_trip(void)
{
    const adiscy_message_t announce = {
        .opcode = ADISCY_ANNOUNCE,
        .transaction_id = UINT32_C(0x10203040),
        .device_id = UINT64_C(0xfedcba9876543210),
        .address = ADISCY_UNASSIGNED_ADDRESS
    };
    frame_t frame;
    adiscy_message_t decoded;

    assert(adiscy_encode(&frame, 0x10u, ADISCY_UNASSIGNED_ADDRESS, 7u,
                         &announce));
    assert(adiscy_decode(&frame, &decoded));
    assert(decoded.opcode == announce.opcode);
    assert(decoded.transaction_id == announce.transaction_id);
    assert(decoded.device_id == announce.device_id);
    assert(decoded.address == announce.address);
}

static void test_rejects_malformed_or_reserved_assignment(void)
{
    const adiscy_message_t assign = {
        .opcode = ADISCY_ASSIGN,
        .device_id = 1u,
        .address = ADISCY_UNASSIGNED_ADDRESS
    };
    frame_t frame;
    adiscy_message_t decoded;

    assert(!adiscy_encode(&frame, 0x10u, 0x01u, 0u, &assign));

    const adiscy_message_t discover = {
        .opcode = ADISCY_DISCOVER
    };
    assert(adiscy_encode(&frame, ADISCY_BROADCAST_ADDRESS, 0x10u, 0u,
                         &discover));
    frame.payload[1] = 2u;
    memset(&decoded, 0xa5, sizeof(decoded));
    const adiscy_message_t unchanged = decoded;
    assert(!adiscy_decode(&frame, &decoded));
    assert(decoded.opcode == unchanged.opcode);
    assert(decoded.transaction_id == unchanged.transaction_id);
    assert(decoded.device_id == unchanged.device_id);
    assert(decoded.address == unchanged.address);
    assert(decoded.accepted == unchanged.accepted);
}

int main(void)
{
    test_discover_round_trip();
    test_assign_result_round_trip();
    test_announce_round_trip();
    test_rejects_malformed_or_reserved_assignment();
    return 0;
}

#else

int main(void)
{
    return 0;
}

#endif
