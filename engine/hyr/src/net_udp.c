#define _POSIX_C_SOURCE 200809L
#include "hyr/hyr_net_udp.h"
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET hyr_socket_handle;
#define HYR_INVALID_SOCKET INVALID_SOCKET
#else
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int hyr_socket_handle;
#define HYR_INVALID_SOCKET (-1)
#endif

struct HyrUdpSocket {
    hyr_socket_handle handle;
    uint16_t local_port;
#if defined(_WIN32)
    uint8_t winsock_started;
#endif
};
static void close_handle(hyr_socket_handle h) {
#if defined(_WIN32)
    (void)closesocket(h);
#else
    (void)close(h);
#endif
}

HyrUdpSocket *hyr_udp_socket_open(const char *bind_ipv4,uint16_t port) {
    HyrUdpSocket *s; struct sockaddr_in addr;
#if defined(_WIN32)
    int addr_len=(int)sizeof(addr); WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data)!=0) return NULL;
#else
    socklen_t addr_len=(socklen_t)sizeof(addr);
#endif
    hyr_socket_handle h;
    if(bind_ipv4==NULL || bind_ipv4[0]==0) {
#if defined(_WIN32)
        WSACleanup();
#endif
        return NULL;
    }
    h=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(h==HYR_INVALID_SOCKET) {
#if defined(_WIN32)
        WSACleanup();
#endif
        return NULL;
    }
    memset(&addr,0,sizeof(addr)); addr.sin_family=AF_INET; addr.sin_port=htons(port);
    if(inet_pton(AF_INET,bind_ipv4,&addr.sin_addr)!=1 ||
       bind(h,(const struct sockaddr *)&addr,(int)sizeof(addr))!=0) {
        close_handle(h);
#if defined(_WIN32)
        WSACleanup();
#endif
        return NULL;
    }
    memset(&addr,0,sizeof(addr));
    if(getsockname(h,(struct sockaddr *)&addr,&addr_len)!=0) {
        close_handle(h);
#if defined(_WIN32)
        WSACleanup();
#endif
        return NULL;
    }
    s=(HyrUdpSocket *)calloc(1u,sizeof(*s));
    if(s==NULL) {
        close_handle(h);
#if defined(_WIN32)
        WSACleanup();
#endif
        return NULL;
    }
    s->handle=h; s->local_port=ntohs(addr.sin_port);
#if defined(_WIN32)
    s->winsock_started=1u;
#endif
    return s;
}
void hyr_udp_socket_close(HyrUdpSocket *s) {
    if(s==NULL) return;
    if(s->handle!=HYR_INVALID_SOCKET) close_handle(s->handle);
#if defined(_WIN32)
    if(s->winsock_started!=0u) WSACleanup();
#endif
    free(s);
}
uint16_t hyr_udp_socket_local_port(const HyrUdpSocket *s) { return s==NULL?0u:s->local_port; }

HyrUdpStatus hyr_udp_socket_send(HyrUdpSocket *s,const char *ip,uint16_t port,const void *data,size_t n) {
    struct sockaddr_in peer; int sent;
    if(s==NULL || s->handle==HYR_INVALID_SOCKET || ip==NULL || port==0u ||
       (n!=0u&&data==NULL) || n>65507u) return HYR_UDP_INVALID;
    memset(&peer,0,sizeof(peer)); peer.sin_family=AF_INET; peer.sin_port=htons(port);
    if(inet_pton(AF_INET,ip,&peer.sin_addr)!=1) return HYR_UDP_INVALID;
#if defined(_WIN32)
    sent=sendto(s->handle,(const char *)data,(int)n,0,(const struct sockaddr *)&peer,(int)sizeof(peer));
#else
    sent=(int)sendto(s->handle,data,n,0,(const struct sockaddr *)&peer,(socklen_t)sizeof(peer));
#endif
    return sent>=0 && (size_t)sent==n?HYR_UDP_OK:HYR_UDP_IO_ERROR;
}

HyrUdpStatus hyr_udp_socket_receive(HyrUdpSocket *s,int timeout,void *data,size_t cap,size_t *got,
                                    char ip[16],uint16_t *port) {
    struct sockaddr_in peer;
#if defined(_WIN32)
    int peer_len=(int)sizeof(peer);
#else
    socklen_t peer_len=(socklen_t)sizeof(peer);
#endif
    int ready,received;
    if(got!=NULL) *got=0u;
    if(s==NULL || s->handle==HYR_INVALID_SOCKET || timeout < -1 || data==NULL ||
       cap==0u || cap>65507u || got==NULL || ip==NULL || port==NULL) return HYR_UDP_INVALID;
#if defined(_WIN32)
    {
        fd_set read_set; struct timeval tv;
        FD_ZERO(&read_set); FD_SET(s->handle,&read_set);
        tv.tv_sec=timeout<0?0:timeout/1000; tv.tv_usec=timeout<0?0:(timeout%1000)*1000;
        ready=select(0,&read_set,NULL,NULL,timeout<0?NULL:&tv);
    }
#else
    {
        struct pollfd pfd; pfd.fd=s->handle; pfd.events=POLLIN; pfd.revents=0;
        do { ready=poll(&pfd,1u,timeout); } while(ready<0 && errno==EINTR);
        if(ready>0 && (pfd.revents&(POLLERR|POLLHUP|POLLNVAL))!=0) return HYR_UDP_IO_ERROR;
    }
#endif
    if(ready==0) return HYR_UDP_TIMEOUT;
    if(ready<0) return HYR_UDP_IO_ERROR;
#if defined(_WIN32)
    received=recvfrom(s->handle,(char *)data,(int)cap,0,(struct sockaddr *)&peer,&peer_len);
#else
    received=(int)recvfrom(s->handle,data,cap,0,(struct sockaddr *)&peer,&peer_len);
#endif
    if(received<0) return HYR_UDP_IO_ERROR;
    if(inet_ntop(AF_INET,&peer.sin_addr,ip,16u)==NULL) return HYR_UDP_IO_ERROR;
    *port=ntohs(peer.sin_port); *got=(size_t)received; return HYR_UDP_OK;
}
HyrNetStatus hyr_net_udp_send_secure(HyrUdpSocket *s,HyrNetSession *session,const char *ip,uint16_t port,
                                     const void *payload,size_t n) {
    uint8_t packet[HYR_NET_PACKET_HEADER_BYTES+HYR_NET_MAX_PAYLOAD_BYTES+HYR_NET_PACKET_TAG_BYTES];
    size_t packet_n=0u; HyrNetStatus status;
    status=hyr_net_session_seal(session,payload,n,packet,sizeof(packet),&packet_n);
    if(status!=HYR_NET_OK) return status;
    return hyr_udp_socket_send(s,ip,port,packet,packet_n)==HYR_UDP_OK?HYR_NET_OK:HYR_NET_IO_ERROR;
}
HyrNetStatus hyr_net_udp_receive_secure(HyrUdpSocket *s,HyrNetSession *session,int timeout,
                                        void *payload,size_t cap,size_t *n,char ip[16],uint16_t *port) {
    uint8_t packet[HYR_NET_PACKET_HEADER_BYTES+HYR_NET_MAX_PAYLOAD_BYTES+HYR_NET_PACKET_TAG_BYTES];
    size_t packet_n=0u; HyrUdpStatus status;
    status=hyr_udp_socket_receive(s,timeout,packet,sizeof(packet),&packet_n,ip,port);
    if(status==HYR_UDP_TIMEOUT) return HYR_NET_TIMEOUT;
    if(status!=HYR_UDP_OK) return HYR_NET_IO_ERROR;
    return hyr_net_session_open(session,packet,packet_n,payload,cap,n);
}
