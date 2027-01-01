#include "hyr/hyr_host_net_udp.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define HYR_UDP4_RECEIVE_BYTES (HYR_NET_MAX_DATAGRAM_BYTES + 1u)

struct HyrUdp4Socket {
    int descriptor;
};

static int address_valid(const HyrUdp4Address *address) {
    return address != NULL && address->port != 0u;
}

static struct sockaddr_in to_sockaddr(const HyrUdp4Address *address) {
    struct sockaddr_in native_address;
    memset(&native_address, 0, sizeof(native_address));
    native_address.sin_family = AF_INET;
    native_address.sin_port = htons(address->port);
    memcpy(&native_address.sin_addr.s_addr, address->octets, sizeof(address->octets));
    return native_address;
}

static void from_sockaddr(
    const struct sockaddr_in *native_address,
    HyrUdp4Address *address) {
    memcpy(address->octets, &native_address->sin_addr.s_addr, sizeof(address->octets));
    address->port = ntohs(native_address->sin_port);
}

HyrUdp4Socket *hyr_udp4_open(const char *bind_ipv4, uint16_t port) {
    const char *address_text =
        (bind_ipv4 == NULL || bind_ipv4[0] == '\0') ? "0.0.0.0" : bind_ipv4;
    struct sockaddr_in address;
    HyrUdp4Socket *socket_handle;
    int descriptor;
    int flags;
    int reuse = 1;

    descriptor = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (descriptor < 0) return NULL;

    flags = fcntl(descriptor, F_GETFL, 0);
    if (flags < 0 || fcntl(descriptor, F_SETFL, flags | O_NONBLOCK) < 0 ||
        setsockopt(descriptor, SOL_SOCKET, SO_REUSEADDR,
            &reuse, (socklen_t)sizeof(reuse)) < 0) {
        (void)close(descriptor);
        return NULL;
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    if (inet_pton(AF_INET, address_text, &address.sin_addr) != 1 ||
        bind(descriptor, (const struct sockaddr *)&address,
            (socklen_t)sizeof(address)) < 0) {
        (void)close(descriptor);
        return NULL;
    }

    socket_handle = (HyrUdp4Socket *)malloc(sizeof(*socket_handle));
    if (socket_handle == NULL) {
        (void)close(descriptor);
        return NULL;
    }
    socket_handle->descriptor = descriptor;
    return socket_handle;
}

void hyr_udp4_close(HyrUdp4Socket *socket_handle) {
    if (socket_handle == NULL) return;
    if (socket_handle->descriptor >= 0) {
        (void)close(socket_handle->descriptor);
        socket_handle->descriptor = -1;
    }
    free(socket_handle);
}

HyrUdpStatus hyr_udp4_local_address(
    HyrUdp4Socket *socket_handle, HyrUdp4Address *out_address) {
    struct sockaddr_in address;
    socklen_t address_bytes = (socklen_t)sizeof(address);
    if (socket_handle == NULL || socket_handle->descriptor < 0 ||
        out_address == NULL) return HYR_UDP_INVALID;
    memset(&address, 0, sizeof(address));
    if (getsockname(socket_handle->descriptor,
            (struct sockaddr *)&address, &address_bytes) < 0) {
        return HYR_UDP_SYSTEM_ERROR;
    }
    from_sockaddr(&address, out_address);
    return HYR_UDP_OK;
}

HyrUdpStatus hyr_udp4_send(
    HyrUdp4Socket *socket_handle,
    const HyrUdp4Address *destination,
    const uint8_t *datagram,
    size_t datagram_bytes) {
    struct sockaddr_in address;
    ssize_t sent;
    if (socket_handle == NULL || socket_handle->descriptor < 0 ||
        !address_valid(destination) ||
        (datagram == NULL && datagram_bytes != 0u)) return HYR_UDP_INVALID;
    if (datagram_bytes > HYR_NET_MAX_DATAGRAM_BYTES) return HYR_UDP_TOO_LARGE;
    address = to_sockaddr(destination);
    do {
        sent = sendto(socket_handle->descriptor, datagram, datagram_bytes, 0,
            (const struct sockaddr *)&address, (socklen_t)sizeof(address));
    } while (sent < 0 && errno == EINTR);
    if (sent < 0) {
        return (errno == EAGAIN || errno == EWOULDBLOCK)
            ? HYR_UDP_WOULD_BLOCK : HYR_UDP_SYSTEM_ERROR;
    }
    return (size_t)sent == datagram_bytes ? HYR_UDP_OK : HYR_UDP_SYSTEM_ERROR;
}

HyrUdpStatus hyr_udp4_receive(
    HyrUdp4Socket *socket_handle,
    HyrUdp4Address *out_sender,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_required_bytes) {
    uint8_t scratch[HYR_UDP4_RECEIVE_BYTES];
    struct sockaddr_in sender;
    socklen_t sender_bytes = (socklen_t)sizeof(sender);
    ssize_t received;
    if (socket_handle == NULL || socket_handle->descriptor < 0 ||
        out_sender == NULL || out_required_bytes == NULL ||
        (output == NULL && output_capacity != 0u)) return HYR_UDP_INVALID;

    memset(&sender, 0, sizeof(sender));
    do {
        received = recvfrom(socket_handle->descriptor,
            scratch, sizeof(scratch), 0,
            (struct sockaddr *)&sender, &sender_bytes);
    } while (received < 0 && errno == EINTR);
    if (received < 0) {
        return (errno == EAGAIN || errno == EWOULDBLOCK)
            ? HYR_UDP_WOULD_BLOCK : HYR_UDP_SYSTEM_ERROR;
    }
    if ((size_t)received > HYR_NET_MAX_DATAGRAM_BYTES) return HYR_UDP_TOO_LARGE;

    *out_required_bytes = (size_t)received;
    if (output_capacity < (size_t)received ||
        (received != 0 && output == NULL)) return HYR_UDP_BUFFER_SMALL;

    from_sockaddr(&sender, out_sender);
    if (received != 0) memcpy(output, scratch, (size_t)received);
    return HYR_UDP_OK;
}
