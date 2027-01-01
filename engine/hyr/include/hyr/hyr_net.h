#ifndef HYR_NET_H
#define HYR_NET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_NET_PROTOCOL_VERSION 1u
#define HYR_NET_HEADER_BYTES 44u
#define HYR_NET_MAX_DATAGRAM_BYTES 1200u
#define HYR_NET_MAX_PAYLOAD_BYTES (HYR_NET_MAX_DATAGRAM_BYTES - HYR_NET_HEADER_BYTES)

typedef enum HyrNetStatus {
    HYR_NET_OK = 0,
    HYR_NET_INVALID,
    HYR_NET_BUFFER_SMALL,
    HYR_NET_CORRUPT,
    HYR_NET_WRONG_SESSION,
    HYR_NET_WRONG_PEER,
    HYR_NET_DUPLICATE,
    HYR_NET_STALE,
    HYR_NET_UNSUPPORTED_VERSION,
    HYR_NET_SEQUENCE_EXHAUSTED
} HyrNetStatus;

typedef enum HyrNetPacketType {
    HYR_NET_PACKET_HELLO = 1,
    HYR_NET_PACKET_WELCOME = 2,
    HYR_NET_PACKET_INPUT = 3,
    HYR_NET_PACKET_SNAPSHOT = 4,
    HYR_NET_PACKET_RPC = 5,
    HYR_NET_PACKET_PING = 6,
    HYR_NET_PACKET_PONG = 7,
    HYR_NET_PACKET_DISCONNECT = 8
} HyrNetPacketType;

typedef struct HyrNetPeer {
    uint64_t session_id;
    uint32_t local_peer_id;
    uint32_t remote_peer_id;
    uint32_t next_send_sequence;
    uint32_t receive_highest_sequence;
    uint32_t receive_previous_mask;
    uint32_t remote_ack;
    uint32_t remote_ack_bits;
    uint8_t has_received;
    uint8_t has_remote_ack;
} HyrNetPeer;

typedef struct HyrNetPacket {
    HyrNetPacketType type;
    uint32_t sequence;
    uint32_t acknowledgement;
    uint32_t acknowledgement_bits;
    uint16_t payload_length;
    uint8_t payload[HYR_NET_MAX_PAYLOAD_BYTES];
} HyrNetPacket;

/* The engine owns protocol state; the host owns UDP sockets and datagram I/O.
 * One HyrNetPeer represents one authenticated-at-the-session-layer peer route.
 * This v1 envelope provides corruption and replay detection, not encryption,
 * peer authentication, NAT traversal or reliable retransmission. */
HyrNetStatus hyr_net_peer_init(
    HyrNetPeer *peer, uint64_t session_id,
    uint32_t local_peer_id, uint32_t remote_peer_id);
HyrNetStatus hyr_net_encode(
    HyrNetPeer *peer,
    HyrNetPacketType type,
    const uint8_t *payload,
    size_t payload_length,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes);
HyrNetStatus hyr_net_decode(
    HyrNetPeer *peer,
    const uint8_t *datagram,
    size_t datagram_bytes,
    HyrNetPacket *out_packet);
int hyr_net_peer_acknowledges(const HyrNetPeer *peer, uint32_t sequence);

#ifdef __cplusplus
}
#endif
#endif
