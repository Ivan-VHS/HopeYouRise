#include "hyr/hyr_host_net_udp.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void) {
    HyrUdp4Socket *sender = hyr_udp4_open("127.0.0.1", 0u);
    HyrUdp4Socket *receiver = hyr_udp4_open("127.0.0.1", 0u);
    HyrUdp4Address sender_address;
    HyrUdp4Address receiver_address;
    HyrUdp4Address actual_sender;
    HyrNetPeer sending_peer;
    HyrNetPeer receiving_peer;
    HyrNetPacket packet;
    const uint8_t payload[] = { 0x48u, 0x59u, 0x52u, 0x21u, 0x7fu };
    uint8_t received[8];
    uint8_t received_datagram[HYR_NET_MAX_DATAGRAM_BYTES];
    uint8_t encoded_datagram[HYR_NET_MAX_DATAGRAM_BYTES];
    uint8_t oversized[HYR_NET_MAX_DATAGRAM_BYTES + 1u];
    size_t required = 0u;

    assert(sender != NULL);
    assert(receiver != NULL);
    assert(hyr_udp4_local_address(sender, &sender_address) == HYR_UDP_OK);
    assert(hyr_udp4_local_address(receiver, &receiver_address) == HYR_UDP_OK);
    assert(sender_address.port != 0u);
    assert(receiver_address.port != 0u);

    assert(hyr_udp4_send(sender, &receiver_address,
        payload, sizeof(payload)) == HYR_UDP_OK);
    assert(hyr_udp4_receive(receiver, &actual_sender,
        received, sizeof(received), &required) == HYR_UDP_OK);
    assert(required == sizeof(payload));
    assert(memcmp(received, payload, sizeof(payload)) == 0);
    assert(actual_sender.port == sender_address.port);
    assert(memcmp(actual_sender.octets, sender_address.octets, 4u) == 0);

    assert(hyr_net_peer_init(&sending_peer, 0x11223344u, 1u, 2u) == HYR_NET_OK);
    assert(hyr_net_peer_init(&receiving_peer, 0x11223344u, 2u, 1u) == HYR_NET_OK);
    assert(hyr_net_encode(&sending_peer, HYR_NET_PACKET_HELLO,
        payload, sizeof(payload), encoded_datagram, sizeof(encoded_datagram),
        &required) == HYR_NET_OK);
    assert(hyr_udp4_send(sender, &receiver_address,
        encoded_datagram, required) == HYR_UDP_OK);
    assert(hyr_udp4_receive(receiver, &actual_sender,
        received_datagram, sizeof(received_datagram), &required) == HYR_UDP_OK);
    assert(hyr_net_decode(&receiving_peer, received_datagram, required,
        &packet) == HYR_NET_OK);
    assert(packet.type == HYR_NET_PACKET_HELLO);
    assert(packet.payload_length == sizeof(payload));
    assert(memcmp(packet.payload, payload, sizeof(payload)) == 0);

    assert(hyr_udp4_receive(receiver, &actual_sender,
        received, sizeof(received), &required) == HYR_UDP_WOULD_BLOCK);

    assert(hyr_udp4_send(sender, &receiver_address,
        payload, sizeof(payload)) == HYR_UDP_OK);
    assert(hyr_udp4_receive(receiver, &actual_sender,
        received, 2u, &required) == HYR_UDP_BUFFER_SMALL);
    assert(required == sizeof(payload));

    memset(oversized, 0, sizeof(oversized));
    assert(hyr_udp4_send(sender, &receiver_address,
        oversized, sizeof(oversized)) == HYR_UDP_TOO_LARGE);
    assert(hyr_udp4_send(sender, &receiver_address,
        NULL, 1u) == HYR_UDP_INVALID);

    receiver_address.port = 0u;
    assert(hyr_udp4_send(sender, &receiver_address,
        payload, sizeof(payload)) == HYR_UDP_INVALID);
    assert(hyr_udp4_open("not-an-ip", 0u) == NULL);

    hyr_udp4_close(sender);
    hyr_udp4_close(receiver);
    hyr_udp4_close(NULL);
    return 0;
}
