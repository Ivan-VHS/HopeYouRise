#include "hyr/hyr_net.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void) {
    HyrNetPeer alice;
    HyrNetPeer bob;
    HyrNetPeer wrong_session;
    HyrNetPeer exhausted_peer;
    HyrNetPacket packet;
    HyrNetPacket unchanged;
    uint8_t datagram[HYR_NET_MAX_DATAGRAM_BYTES];
    const uint8_t hello[] = { 0x10u, 0x20u, 0x30u };
    size_t required = 0u;
    uint32_t index;
    uint8_t saved[HYR_NET_MAX_DATAGRAM_BYTES];

    assert(hyr_net_peer_init(&alice, 99u, 1u, 2u) == HYR_NET_OK);
    assert(hyr_net_peer_init(&bob, 99u, 2u, 1u) == HYR_NET_OK);
    assert(hyr_net_peer_init(&wrong_session, 100u, 2u, 1u) == HYR_NET_OK);
    assert(hyr_net_peer_init(&alice, 0u, 1u, 2u) == HYR_NET_INVALID);
    assert(hyr_net_peer_init(&alice, 99u, 1u, 2u) == HYR_NET_OK);

    assert(hyr_net_encode(&alice, HYR_NET_PACKET_HELLO,
        hello, sizeof(hello), NULL, 0u, &required) == HYR_NET_BUFFER_SMALL);
    assert(required == HYR_NET_HEADER_BYTES + sizeof(hello));
    assert(alice.next_send_sequence == 1u);
    assert(hyr_net_encode(&alice, HYR_NET_PACKET_HELLO,
        hello, sizeof(hello), datagram, sizeof(datagram), &required) == HYR_NET_OK);
    memcpy(saved, datagram, required);
    assert(hyr_net_decode(&bob, datagram, required, &packet) == HYR_NET_OK);
    assert(packet.type == HYR_NET_PACKET_HELLO);
    assert(packet.sequence == 1u);
    assert(packet.payload_length == sizeof(hello));
    assert(memcmp(packet.payload, hello, sizeof(hello)) == 0);

    assert(hyr_net_encode(&bob, HYR_NET_PACKET_WELCOME,
        NULL, 0u, datagram, sizeof(datagram), &required) == HYR_NET_OK);
    assert(hyr_net_decode(&alice, datagram, required, &packet) == HYR_NET_OK);
    assert(packet.acknowledgement == 1u);
    assert(hyr_net_peer_acknowledges(&alice, 1u) == 1);

    memset(&unchanged, 0xA5, sizeof(unchanged));
    packet = unchanged;
    assert(hyr_net_decode(&alice, datagram, required, &packet) == HYR_NET_DUPLICATE);
    assert(memcmp(&packet, &unchanged, sizeof(packet)) == 0);

    assert(hyr_net_decode(&wrong_session, saved, HYR_NET_HEADER_BYTES + sizeof(hello),
        &packet) == HYR_NET_WRONG_SESSION);

    saved[required - 1u] ^= 0x01u;
    assert(hyr_net_decode(&bob, saved, HYR_NET_HEADER_BYTES + sizeof(hello),
        &packet) == HYR_NET_CORRUPT);

    /* Bob's next sequence is 2. Deliver 2, 4, then 3 to exercise reordering. */
    assert(hyr_net_encode(&bob, HYR_NET_PACKET_INPUT,
        hello, sizeof(hello), datagram, sizeof(datagram), &required) == HYR_NET_OK);
    assert(hyr_net_decode(&alice, datagram, required, &packet) == HYR_NET_OK);
    assert(packet.sequence == 2u);

    assert(hyr_net_encode(&bob, HYR_NET_PACKET_INPUT,
        hello, sizeof(hello), datagram, sizeof(datagram), &required) == HYR_NET_OK);
    assert(hyr_net_encode(&bob, HYR_NET_PACKET_INPUT,
        hello, sizeof(hello), saved, sizeof(saved), &required) == HYR_NET_OK);
    assert(hyr_net_decode(&alice, saved, required, &packet) == HYR_NET_OK);
    assert(packet.sequence == 4u);
    assert(hyr_net_decode(&alice, datagram, required, &packet) == HYR_NET_OK);
    assert(packet.sequence == 3u);
    assert(hyr_net_decode(&alice, datagram, required, &packet) == HYR_NET_DUPLICATE);
    assert(hyr_net_peer_acknowledges(&bob, 1u) == 0);

    /* Move the receive window forward by exactly 32 packets. Sequence 4
     * was already accepted and must remain marked at replay bit 31. */
    for (index = 0u; index < 31u; ++index) {
        assert(hyr_net_encode(&bob, HYR_NET_PACKET_INPUT,
            hello, sizeof(hello), datagram, sizeof(datagram), &required) == HYR_NET_OK);
    }
    assert(hyr_net_encode(&bob, HYR_NET_PACKET_INPUT,
        hello, sizeof(hello), datagram, sizeof(datagram), &required) == HYR_NET_OK);
    assert(hyr_net_decode(&alice, datagram, required, &packet) == HYR_NET_OK);
    assert(packet.sequence == 36u);
    assert(hyr_net_decode(&alice, saved, HYR_NET_HEADER_BYTES + sizeof(hello),
        &packet) == HYR_NET_DUPLICATE);

    assert(hyr_net_encode(&alice, HYR_NET_PACKET_PING,
        NULL, HYR_NET_MAX_PAYLOAD_BYTES + 1u,
        datagram, sizeof(datagram), &required) == HYR_NET_INVALID);
    assert(hyr_net_decode(&bob, datagram, 3u, &packet) == HYR_NET_INVALID);

    assert(hyr_net_peer_init(&exhausted_peer, 101u, 10u, 11u) == HYR_NET_OK);
    exhausted_peer.next_send_sequence = UINT32_MAX;
    assert(hyr_net_encode(&exhausted_peer, HYR_NET_PACKET_PING,
        NULL, 0u, datagram, sizeof(datagram), &required) == HYR_NET_OK);
    assert(datagram[24] == 0xffu && datagram[25] == 0xffu &&
        datagram[26] == 0xffu && datagram[27] == 0xffu);
    assert(exhausted_peer.next_send_sequence == 0u);
    assert(hyr_net_encode(&exhausted_peer, HYR_NET_PACKET_PING,
        NULL, 0u, datagram, sizeof(datagram), &required) ==
        HYR_NET_SEQUENCE_EXHAUSTED);
    return 0;
}
