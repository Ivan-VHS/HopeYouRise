#ifndef HYR_NET_H
#define HYR_NET_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define HYR_NET_PSK_BYTES 32u
#define HYR_NET_NONCE_BYTES 16u
#define HYR_NET_PACKET_HEADER_BYTES 24u
#define HYR_NET_PACKET_TAG_BYTES 16u
#define HYR_NET_MAX_PAYLOAD_BYTES 1200u
#define HYR_NET_REPLAY_WINDOW_BITS 64u

typedef struct HyrNetSession HyrNetSession;
typedef enum HyrNetRole { HYR_NET_ROLE_CLIENT = 1, HYR_NET_ROLE_SERVER = 2 } HyrNetRole;
typedef enum HyrNetStatus {
    HYR_NET_OK = 0, HYR_NET_INVALID, HYR_NET_AUTH_FAILED, HYR_NET_REPLAYED,
    HYR_NET_WRONG_SESSION, HYR_NET_BUFFER_SMALL, HYR_NET_SEQUENCE_EXHAUSTED,
    HYR_NET_CRYPTO_ERROR, HYR_NET_IO_ERROR, HYR_NET_TIMEOUT
} HyrNetStatus;

typedef struct HyrNetSessionConfig {
    uint8_t pre_shared_key[HYR_NET_PSK_BYTES];
    uint8_t client_nonce[HYR_NET_NONCE_BYTES];
    uint8_t server_nonce[HYR_NET_NONCE_BYTES];
    uint64_t session_id;
    HyrNetRole role;
} HyrNetSessionConfig;

/* Calls on one session are serialized by the owner. PSK/nonces must be
 * provisioned by an authenticated handshake or trusted broker. This API
 * derives directional keys; it does not implement key exchange itself. */
HyrNetSession *hyr_net_session_create(const HyrNetSessionConfig *config);
void hyr_net_session_destroy(HyrNetSession *session);
HyrNetStatus hyr_net_session_seal(HyrNetSession *session,
    const void *plaintext, size_t plaintext_bytes,
    uint8_t *packet, size_t packet_capacity, size_t *packet_bytes);
HyrNetStatus hyr_net_session_open(HyrNetSession *session,
    const uint8_t *packet, size_t packet_bytes,
    void *plaintext, size_t plaintext_capacity, size_t *plaintext_bytes);
uint64_t hyr_net_session_next_send_sequence(const HyrNetSession *session);
uint64_t hyr_net_session_received_highest_sequence(const HyrNetSession *session);
#ifdef __cplusplus
}
#endif
#endif
