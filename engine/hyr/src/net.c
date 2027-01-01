#include "hyr/hyr_net.h"

#include <string.h>
#include <stdint.h>

#define HYR_NET_CRC_OFFSET 40u
#define HYR_NET_MAGIC "HYRN"

static void put_u16(uint8_t *output, uint16_t value) {
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)(value >> 8);
}

static void put_u32(uint8_t *output, uint32_t value) {
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)(value >> 8);
    output[2] = (uint8_t)(value >> 16);
    output[3] = (uint8_t)(value >> 24);
}

static void put_u64(uint8_t *output, uint64_t value) {
    put_u32(output, (uint32_t)value);
    put_u32(output + 4u, (uint32_t)(value >> 32));
}

static uint16_t get_u16(const uint8_t *input) {
    return (uint16_t)((uint16_t)input[0] | ((uint16_t)input[1] << 8));
}

static uint32_t get_u32(const uint8_t *input) {
    return (uint32_t)input[0] |
        ((uint32_t)input[1] << 8) |
        ((uint32_t)input[2] << 16) |
        ((uint32_t)input[3] << 24);
}

static uint64_t get_u64(const uint8_t *input) {
    return (uint64_t)get_u32(input) | ((uint64_t)get_u32(input + 4u) << 32);
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *bytes, size_t length) {
    size_t index;
    for (index = 0u; index < length; ++index) {
        uint32_t bit;
        crc ^= bytes[index];
        for (bit = 0u; bit < 8u; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (UINT32_C(0xedb88320) & mask);
        }
    }
    return crc;
}

static uint32_t datagram_crc(const uint8_t *datagram, size_t payload_length) {
    uint32_t crc = UINT32_C(0xffffffff);
    crc = crc32_update(crc, datagram, HYR_NET_CRC_OFFSET);
    crc = crc32_update(crc, datagram + HYR_NET_HEADER_BYTES, payload_length);
    return ~crc;
}

static int packet_type_valid(uint8_t type) {
    return type >= (uint8_t)HYR_NET_PACKET_HELLO &&
        type <= (uint8_t)HYR_NET_PACKET_DISCONNECT;
}

static void accept_sequence(HyrNetPeer *peer, uint32_t sequence) {
    if (peer->has_received == 0u) {
        peer->receive_highest_sequence = sequence;
        peer->receive_previous_mask = 0u;
        peer->has_received = 1u;
        return;
    }
    {
        uint32_t ahead = sequence - peer->receive_highest_sequence;
        if (ahead != 0u && ahead < UINT32_C(0x80000000)) {
            if (ahead > 32u) {
                peer->receive_previous_mask = 0u;
            } else if (ahead == 32u) {
                /* The former highest packet moves to bit 31. Avoid shifting
                 * a 32-bit value by its width, which is undefined in C. */
                peer->receive_previous_mask = UINT32_C(1) << 31u;
            } else {
                peer->receive_previous_mask =
                    (peer->receive_previous_mask << ahead) |
                    (UINT32_C(1) << (ahead - 1u));
            }
            peer->receive_highest_sequence = sequence;
        } else {
            uint32_t behind = peer->receive_highest_sequence - sequence;
            if (behind > 0u && behind <= 32u) {
                peer->receive_previous_mask |= UINT32_C(1) << (behind - 1u);
            }
        }
    }
}

static HyrNetStatus check_sequence(const HyrNetPeer *peer, uint32_t sequence) {
    uint32_t ahead;
    uint32_t behind;
    if (sequence == 0u) return HYR_NET_CORRUPT;
    if (peer->has_received == 0u) return HYR_NET_OK;
    ahead = sequence - peer->receive_highest_sequence;
    if (ahead != 0u && ahead < UINT32_C(0x80000000)) return HYR_NET_OK;
    behind = peer->receive_highest_sequence - sequence;
    if (behind == 0u) return HYR_NET_DUPLICATE;
    if (behind > 32u) return HYR_NET_STALE;
    return (peer->receive_previous_mask & (UINT32_C(1) << (behind - 1u))) != 0u
        ? HYR_NET_DUPLICATE : HYR_NET_OK;
}

HyrNetStatus hyr_net_peer_init(
    HyrNetPeer *peer, uint64_t session_id,
    uint32_t local_peer_id, uint32_t remote_peer_id) {
    if (peer == NULL || session_id == 0u || local_peer_id == 0u ||
        remote_peer_id == 0u || local_peer_id == remote_peer_id) return HYR_NET_INVALID;
    memset(peer, 0, sizeof(*peer));
    peer->session_id = session_id;
    peer->local_peer_id = local_peer_id;
    peer->remote_peer_id = remote_peer_id;
    peer->next_send_sequence = 1u;
    return HYR_NET_OK;
}

HyrNetStatus hyr_net_encode(
    HyrNetPeer *peer,
    HyrNetPacketType type,
    const uint8_t *payload,
    size_t payload_length,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes) {
    size_t required;
    uint32_t sequence;
    if (peer == NULL || required_bytes == NULL ||
        peer->session_id == 0u || peer->local_peer_id == 0u ||
        peer->remote_peer_id == 0u || type < HYR_NET_PACKET_HELLO ||
        type > HYR_NET_PACKET_DISCONNECT ||
        (payload == NULL && payload_length != 0u) ||
        payload_length > HYR_NET_MAX_PAYLOAD_BYTES) return HYR_NET_INVALID;
    if (peer->next_send_sequence == 0u) return HYR_NET_SEQUENCE_EXHAUSTED;
    required = HYR_NET_HEADER_BYTES + payload_length;
    *required_bytes = required;
    if (output == NULL || output_capacity < required) return HYR_NET_BUFFER_SMALL;

    sequence = peer->next_send_sequence;
    memcpy(output, HYR_NET_MAGIC, 4u);
    output[4] = (uint8_t)HYR_NET_PROTOCOL_VERSION;
    output[5] = (uint8_t)type;
    output[6] = 0u;
    output[7] = (uint8_t)HYR_NET_HEADER_BYTES;
    put_u64(output + 8u, peer->session_id);
    put_u32(output + 16u, peer->local_peer_id);
    put_u32(output + 20u, peer->remote_peer_id);
    put_u32(output + 24u, sequence);
    put_u32(output + 28u, peer->has_received != 0u
        ? peer->receive_highest_sequence : 0u);
    put_u32(output + 32u, peer->has_received != 0u
        ? peer->receive_previous_mask : 0u);
    put_u16(output + 36u, (uint16_t)payload_length);
    put_u16(output + 38u, 0u);
    put_u32(output + HYR_NET_CRC_OFFSET, 0u);
    if (payload_length != 0u) memcpy(output + HYR_NET_HEADER_BYTES, payload, payload_length);
    put_u32(output + HYR_NET_CRC_OFFSET, datagram_crc(output, payload_length));

    peer->next_send_sequence =
        sequence == UINT32_MAX ? 0u : sequence + 1u;
    return HYR_NET_OK;
}

HyrNetStatus hyr_net_decode(
    HyrNetPeer *peer,
    const uint8_t *datagram,
    size_t datagram_bytes,
    HyrNetPacket *out_packet) {
    uint16_t payload_length;
    uint32_t sequence;
    uint32_t checksum;
    HyrNetStatus sequence_status;
    HyrNetPacket staged;
    if (peer == NULL || datagram == NULL || out_packet == NULL ||
        datagram_bytes < HYR_NET_HEADER_BYTES ||
        datagram_bytes > HYR_NET_MAX_DATAGRAM_BYTES) return HYR_NET_INVALID;
    if (memcmp(datagram, HYR_NET_MAGIC, 4u) != 0) return HYR_NET_CORRUPT;
    if (datagram[4] != HYR_NET_PROTOCOL_VERSION) return HYR_NET_UNSUPPORTED_VERSION;
    if (datagram[7] != HYR_NET_HEADER_BYTES || datagram[6] != 0u ||
        get_u16(datagram + 38u) != 0u ||
        !packet_type_valid(datagram[5])) return HYR_NET_CORRUPT;
    if (get_u64(datagram + 8u) != peer->session_id) return HYR_NET_WRONG_SESSION;
    if (get_u32(datagram + 16u) != peer->remote_peer_id ||
        get_u32(datagram + 20u) != peer->local_peer_id) return HYR_NET_WRONG_PEER;
    payload_length = get_u16(datagram + 36u);
    if ((size_t)payload_length > HYR_NET_MAX_PAYLOAD_BYTES ||
        datagram_bytes != HYR_NET_HEADER_BYTES + (size_t)payload_length) return HYR_NET_CORRUPT;
    checksum = get_u32(datagram + HYR_NET_CRC_OFFSET);
    if (datagram_crc(datagram, payload_length) != checksum) return HYR_NET_CORRUPT;

    sequence = get_u32(datagram + 24u);
    sequence_status = check_sequence(peer, sequence);
    if (sequence_status != HYR_NET_OK) return sequence_status;

    memset(&staged, 0, sizeof(staged));
    staged.type = (HyrNetPacketType)datagram[5];
    staged.sequence = sequence;
    staged.acknowledgement = get_u32(datagram + 28u);
    staged.acknowledgement_bits = get_u32(datagram + 32u);
    staged.payload_length = payload_length;
    if (payload_length != 0u) {
        memcpy(staged.payload, datagram + HYR_NET_HEADER_BYTES, payload_length);
    }

    accept_sequence(peer, sequence);
    peer->remote_ack = staged.acknowledgement;
    peer->remote_ack_bits = staged.acknowledgement_bits;
    peer->has_remote_ack = (uint8_t)(staged.acknowledgement != 0u);
    *out_packet = staged;
    return HYR_NET_OK;
}

int hyr_net_peer_acknowledges(const HyrNetPeer *peer, uint32_t sequence) {
    uint32_t behind;
    if (peer == NULL || peer->has_remote_ack == 0u || sequence == 0u) return 0;
    if (sequence == peer->remote_ack) return 1;
    behind = peer->remote_ack - sequence;
    if (behind == 0u || behind > 32u) return 0;
    return (peer->remote_ack_bits & (UINT32_C(1) << (behind - 1u))) != 0u;
}
