#ifndef HYR_HOST_NET_UDP_H
#define HYR_HOST_NET_UDP_H

#include "hyr/hyr_net.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HyrUdp4Socket HyrUdp4Socket;

typedef enum HyrUdpStatus {
    HYR_UDP_OK = 0,
    HYR_UDP_INVALID,
    HYR_UDP_WOULD_BLOCK,
    HYR_UDP_BUFFER_SMALL,
    HYR_UDP_TOO_LARGE,
    HYR_UDP_SYSTEM_ERROR
} HyrUdpStatus;

typedef struct HyrUdp4Address {
    uint8_t octets[4];
    uint16_t port; /* Host byte order. */
} HyrUdp4Address;

/* Linux host adapter. Sockets are nonblocking and IPv4-only in this first
 * version. The caller owns the endpoint and all packet buffers. This layer
 * performs no protocol parsing, authentication, encryption or retries. */
HyrUdp4Socket *hyr_udp4_open(const char *bind_ipv4, uint16_t port);
void hyr_udp4_close(HyrUdp4Socket *socket);
HyrUdpStatus hyr_udp4_local_address(
    HyrUdp4Socket *socket, HyrUdp4Address *out_address);
HyrUdpStatus hyr_udp4_send(
    HyrUdp4Socket *socket,
    const HyrUdp4Address *destination,
    const uint8_t *datagram,
    size_t datagram_bytes);
HyrUdpStatus hyr_udp4_receive(
    HyrUdp4Socket *socket,
    HyrUdp4Address *out_sender,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_required_bytes);

#ifdef __cplusplus
}
#endif
#endif
