#include "hyr/hyr_net.h"
#include "hyr/hyr_net_udp.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void make_config(HyrNetSessionConfig *client,HyrNetSessionConfig *server) {
    size_t i; memset(client,0,sizeof(*client));
    for(i=0u;i<HYR_NET_PSK_BYTES;++i) client->pre_shared_key[i]=(uint8_t)(i+1u);
    for(i=0u;i<HYR_NET_NONCE_BYTES;++i) {
        client->client_nonce[i]=(uint8_t)(0x10u+i);
        client->server_nonce[i]=(uint8_t)(0x80u+i);
    }
    client->session_id=UINT64_C(0x1020304050607080);
    client->role=HYR_NET_ROLE_CLIENT; *server=*client; server->role=HYR_NET_ROLE_SERVER;
}
int main(void) {
    HyrNetSessionConfig cc,sc; HyrNetSession *client,*server;
    uint8_t packet[HYR_NET_PACKET_HEADER_BYTES+HYR_NET_MAX_PAYLOAD_BYTES+HYR_NET_PACKET_TAG_BYTES];
    uint8_t response[sizeof(packet)],plain[HYR_NET_MAX_PAYLOAD_BYTES];
    static const uint8_t message[]="deterministic input frame 442";
    static const uint8_t reply[]="accepted frame 442";
    size_t packet_n=0u,plain_n=0u,response_n=0u;
    make_config(&cc,&sc); client=hyr_net_session_create(&cc); server=hyr_net_session_create(&sc);
    assert(client!=NULL && server!=NULL);
    assert(hyr_net_session_seal(client,message,sizeof(message),packet,sizeof(packet),&packet_n)==HYR_NET_OK);
    assert(packet_n==HYR_NET_PACKET_HEADER_BYTES+sizeof(message)+HYR_NET_PACKET_TAG_BYTES);
    assert(hyr_net_session_open(server,packet,packet_n,plain,sizeof(plain),&plain_n)==HYR_NET_OK);
    assert(plain_n==sizeof(message) && memcmp(plain,message,sizeof(message))==0);
    assert(hyr_net_session_received_highest_sequence(server)==1u);
    assert(hyr_net_session_open(server,packet,packet_n,plain,sizeof(plain),&plain_n)==HYR_NET_REPLAYED);
    assert(hyr_net_session_seal(server,reply,sizeof(reply),response,sizeof(response),&response_n)==HYR_NET_OK);
    assert(hyr_net_session_open(client,response,response_n,plain,sizeof(plain),&plain_n)==HYR_NET_OK);
    assert(plain_n==sizeof(reply) && memcmp(plain,reply,sizeof(reply))==0);
    assert(hyr_net_session_seal(client,message,sizeof(message),packet,sizeof(packet),&packet_n)==HYR_NET_OK);
    packet[HYR_NET_PACKET_HEADER_BYTES+1u]^=0x40u;
    assert(hyr_net_session_open(server,packet,packet_n,plain,sizeof(plain),&plain_n)==HYR_NET_AUTH_FAILED);
    assert(hyr_net_session_seal(client,message,sizeof(message),packet,sizeof(packet),&packet_n)==HYR_NET_OK);
    assert(hyr_net_session_open(server,packet,HYR_NET_PACKET_HEADER_BYTES-1u,plain,sizeof(plain),&plain_n)==HYR_NET_INVALID);
    assert(hyr_net_session_next_send_sequence(client)==4u);
    hyr_net_session_destroy(client); hyr_net_session_destroy(server);

    {
        HyrUdpSocket *cs=hyr_udp_socket_open("127.0.0.1",0u);
        HyrUdpSocket *ss=hyr_udp_socket_open("127.0.0.1",0u);
        char peer_ip[16]={0}; uint16_t peer_port=0u;
        static const uint8_t udp_message[]="secure loopback transport";
        make_config(&cc,&sc); client=hyr_net_session_create(&cc); server=hyr_net_session_create(&sc);
        assert(cs!=NULL && ss!=NULL && client!=NULL && server!=NULL);
        assert(hyr_net_udp_send_secure(cs,client,"127.0.0.1",hyr_udp_socket_local_port(ss),
            udp_message,sizeof(udp_message))==HYR_NET_OK);
        assert(hyr_net_udp_receive_secure(ss,server,1000,plain,sizeof(plain),&plain_n,
            peer_ip,&peer_port)==HYR_NET_OK);
        assert(strcmp(peer_ip,"127.0.0.1")==0 && peer_port==hyr_udp_socket_local_port(cs));
        assert(plain_n==sizeof(udp_message) && memcmp(plain,udp_message,sizeof(udp_message))==0);
        hyr_net_session_destroy(client); hyr_net_session_destroy(server);
        hyr_udp_socket_close(cs); hyr_udp_socket_close(ss);
    }
    puts("HYR authenticated UDP tests passed");
    return 0;
}
