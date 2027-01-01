#ifndef HYR_NET_UDP_H
#define HYR_NET_UDP_H
#include "hyr_net.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct HyrUdpSocket HyrUdpSocket;
typedef enum HyrUdpStatus {
    HYR_UDP_OK = 0, HYR_UDP_INVALID, HYR_UDP_IO_ERROR, HYR_UDP_TIMEOUT
} HyrUdpStatus;

HyrUdpSocket *hyr_udp_socket_open(const char *bind_ipv4, uint16_t local_port);
void hyr_udp_socket_close(HyrUdpSocket *socket);
uint16_t hyr_udp_socket_local_port(const HyrUdpSocket *socket);
HyrUdpStatus hyr_udp_socket_send(HyrUdpSocket *socket, const char *peer_ipv4,
    uint16_t peer_port, const void *bytes, size_t byte_count);
HyrUdpStatus hyr_udp_socket_receive(HyrUdpSocket *socket, int timeout_ms,
    void *bytes, size_t capacity, size_t *received_bytes,
    char peer_ipv4[16], uint16_t *peer_port);

HyrNetStatus hyr_net_udp_send_secure(HyrUdpSocket *socket, HyrNetSession *session,
    const char *peer_ipv4, uint16_t peer_port, const void *payload, size_t payload_bytes);
HyrNetStatus hyr_net_udp_receive_secure(HyrUdpSocket *socket, HyrNetSession *session,
    int timeout_ms, void *payload, size_t payload_capacity, size_t *payload_bytes,
    char peer_ipv4[16], uint16_t *peer_port);
#ifdef __cplusplus
}
#endif
#endif
