#include "hyr/hyr_net.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <stdlib.h>
#include <string.h>

#define NET_MAGIC "HYR1"
#define NET_VERSION 1u
#define NET_KEY_BYTES 32u
#define NET_PREFIX_BYTES 4u
#define NET_AEAD_NONCE_BYTES 12u
#define NET_DERIVED_BYTES (NET_KEY_BYTES + NET_PREFIX_BYTES)

struct HyrNetSession {
    uint64_t session_id, next_send_sequence, received_highest_sequence, received_bitmap;
    uint8_t received_any;
    uint8_t send_key[NET_KEY_BYTES], receive_key[NET_KEY_BYTES];
    uint8_t send_prefix[NET_PREFIX_BYTES], receive_prefix[NET_PREFIX_BYTES];
};

static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }
static void put64(uint8_t *p, uint64_t v) {
    unsigned i; for(i=0;i<8u;++i) p[i]=(uint8_t)(v>>(56u-8u*i));
}
static uint16_t get16(const uint8_t *p) { return (uint16_t)(((uint16_t)p[0]<<8)|p[1]); }
static uint64_t get64(const uint8_t *p) {
    uint64_t v=0u; unsigned i; for(i=0;i<8u;++i) v=(v<<8)|p[i]; return v;
}
static void nonce_make(const uint8_t prefix[NET_PREFIX_BYTES], uint64_t seq, uint8_t nonce[NET_AEAD_NONCE_BYTES]) {
    memcpy(nonce,prefix,NET_PREFIX_BYTES); put64(nonce+NET_PREFIX_BYTES,seq);
}
static int derive(const uint8_t psk[HYR_NET_PSK_BYTES], const uint8_t salt[40],
                  const char *label, uint8_t out[NET_DERIVED_BYTES]) {
    EVP_PKEY_CTX *ctx=EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF,NULL);
    size_t out_len=NET_DERIVED_BYTES; int ok=0;
    if(ctx==NULL) return 0;
    if(EVP_PKEY_derive_init(ctx)<=0) goto done;
    if(EVP_PKEY_CTX_set_hkdf_md(ctx,EVP_sha256())<=0) goto done;
    if(EVP_PKEY_CTX_set1_hkdf_salt(ctx,salt,40)<=0) goto done;
    if(EVP_PKEY_CTX_set1_hkdf_key(ctx,psk,(int)HYR_NET_PSK_BYTES)<=0) goto done;
    if(EVP_PKEY_CTX_add1_hkdf_info(ctx,(const uint8_t *)label,(int)strlen(label))<=0) goto done;
    if(EVP_PKEY_derive(ctx,out,&out_len)<=0) goto done;
    ok=out_len==NET_DERIVED_BYTES;
done: EVP_PKEY_CTX_free(ctx); return ok;
}
static void header_make(uint8_t *p,uint64_t sid,uint64_t seq) {
    memcpy(p,NET_MAGIC,4u); p[4]=NET_VERSION; p[5]=0u;
    put16(p+6u,HYR_NET_PACKET_HEADER_BYTES); put64(p+8u,sid); put64(p+16u,seq);
}
static int replay_allowed(const HyrNetSession *s,uint64_t seq) {
    uint64_t delta;
    if(s->received_any==0u || seq>s->received_highest_sequence) return 1;
    delta=s->received_highest_sequence-seq;
    return delta<HYR_NET_REPLAY_WINDOW_BITS &&
        (s->received_bitmap&(UINT64_C(1)<<delta))==0u;
}
static void replay_commit(HyrNetSession *s,uint64_t seq) {
    if(s->received_any==0u) {
        s->received_any=1u; s->received_highest_sequence=seq; s->received_bitmap=1u;
    } else if(seq>s->received_highest_sequence) {
        uint64_t shift=seq-s->received_highest_sequence;
        s->received_bitmap=shift>=HYR_NET_REPLAY_WINDOW_BITS?1u:(s->received_bitmap<<shift)|1u;
        s->received_highest_sequence=seq;
    } else {
        s->received_bitmap|=UINT64_C(1)<<(s->received_highest_sequence-seq);
    }
}

HyrNetSession *hyr_net_session_create(const HyrNetSessionConfig *c) {
    HyrNetSession *s; uint8_t salt[40],c2s[NET_DERIVED_BYTES],s2c[NET_DERIVED_BYTES],nonzero=0u;
    static const char l1[]="HYR UDP v1 client-to-server";
    static const char l2[]="HYR UDP v1 server-to-client";
    size_t i;
    if(c==NULL || c->session_id==0u ||
       (c->role!=HYR_NET_ROLE_CLIENT && c->role!=HYR_NET_ROLE_SERVER)) return NULL;
    for(i=0u;i<HYR_NET_PSK_BYTES;++i) nonzero|=c->pre_shared_key[i];
    if(nonzero==0u || CRYPTO_memcmp(c->client_nonce,c->server_nonce,HYR_NET_NONCE_BYTES)==0) return NULL;
    memcpy(salt,c->client_nonce,16u); memcpy(salt+16u,c->server_nonce,16u); put64(salt+32u,c->session_id);
    if(!derive(c->pre_shared_key,salt,l1,c2s)||!derive(c->pre_shared_key,salt,l2,s2c)) {
        OPENSSL_cleanse(salt,sizeof(salt)); OPENSSL_cleanse(c2s,sizeof(c2s)); OPENSSL_cleanse(s2c,sizeof(s2c)); return NULL;
    }
    s=(HyrNetSession *)calloc(1u,sizeof(*s));
    if(s==NULL) { OPENSSL_cleanse(salt,sizeof(salt)); OPENSSL_cleanse(c2s,sizeof(c2s)); OPENSSL_cleanse(s2c,sizeof(s2c)); return NULL; }
    s->session_id=c->session_id; s->next_send_sequence=1u;
    if(c->role==HYR_NET_ROLE_CLIENT) {
        memcpy(s->send_key,c2s,32u); memcpy(s->send_prefix,c2s+32u,4u);
        memcpy(s->receive_key,s2c,32u); memcpy(s->receive_prefix,s2c+32u,4u);
    } else {
        memcpy(s->send_key,s2c,32u); memcpy(s->send_prefix,s2c+32u,4u);
        memcpy(s->receive_key,c2s,32u); memcpy(s->receive_prefix,c2s+32u,4u);
    }
    OPENSSL_cleanse(salt,sizeof(salt)); OPENSSL_cleanse(c2s,sizeof(c2s)); OPENSSL_cleanse(s2c,sizeof(s2c));
    return s;
}
void hyr_net_session_destroy(HyrNetSession *s) {
    if(s!=NULL) { OPENSSL_cleanse(s,sizeof(*s)); free(s); }
}

HyrNetStatus hyr_net_session_seal(HyrNetSession *s,const void *plain,size_t n,
                                  uint8_t *packet,size_t cap,size_t *written) {
    EVP_CIPHER_CTX *ctx; uint8_t nonce[12]; size_t need; int out_len=0,final_len=0;
    uint64_t seq;
    if(written!=NULL) *written=0u;
    if(s==NULL || written==NULL || packet==NULL || (n!=0u&&plain==NULL) || n>HYR_NET_MAX_PAYLOAD_BYTES) return HYR_NET_INVALID;
    need=24u+n+16u; if(cap<need) return HYR_NET_BUFFER_SMALL;
    if(s->next_send_sequence==0u || s->next_send_sequence==UINT64_MAX) return HYR_NET_SEQUENCE_EXHAUSTED;
    seq=s->next_send_sequence; header_make(packet,s->session_id,seq); nonce_make(s->send_prefix,seq,nonce);
    ctx=EVP_CIPHER_CTX_new(); if(ctx==NULL) return HYR_NET_CRYPTO_ERROR;
    if(EVP_EncryptInit_ex(ctx,EVP_chacha20_poly1305(),NULL,NULL,NULL)<=0) goto fail;
    if(EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_AEAD_SET_IVLEN,12,NULL)<=0) goto fail;
    if(EVP_EncryptInit_ex(ctx,NULL,NULL,s->send_key,nonce)<=0) goto fail;
    if(EVP_EncryptUpdate(ctx,NULL,&out_len,packet,24)<=0) goto fail;
    out_len=0;
    if(n!=0u && EVP_EncryptUpdate(ctx,packet+24u,&out_len,(const uint8_t *)plain,(int)n)<=0) goto fail;
    if(EVP_EncryptFinal_ex(ctx,packet+24u+(size_t)out_len,&final_len)<=0) goto fail;
    if((size_t)(out_len+final_len)!=n) goto fail;
    if(EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_AEAD_GET_TAG,16,packet+24u+n)<=0) goto fail;
    EVP_CIPHER_CTX_free(ctx); OPENSSL_cleanse(nonce,sizeof(nonce));
    ++s->next_send_sequence; *written=need; return HYR_NET_OK;
fail:
    EVP_CIPHER_CTX_free(ctx); OPENSSL_cleanse(nonce,sizeof(nonce)); OPENSSL_cleanse(packet,need);
    return HYR_NET_CRYPTO_ERROR;
}

HyrNetStatus hyr_net_session_open(HyrNetSession *s,const uint8_t *packet,size_t packet_n,
                                  void *plain,size_t cap,size_t *written) {
    EVP_CIPHER_CTX *ctx; uint8_t nonce[12],*temp; uint64_t sid,seq;
    size_t cipher_n; int out_len=0,final_len=0;
    if(written!=NULL) *written=0u;
    if(s==NULL || packet==NULL || written==NULL || packet_n<40u) return HYR_NET_INVALID;
    if(memcmp(packet,NET_MAGIC,4u)!=0 || packet[4]!=NET_VERSION || packet[5]!=0u || get16(packet+6u)!=24u) return HYR_NET_INVALID;
    sid=get64(packet+8u); seq=get64(packet+16u);
    if(sid!=s->session_id) return HYR_NET_WRONG_SESSION;
    if(seq==0u || !replay_allowed(s,seq)) return HYR_NET_REPLAYED;
    cipher_n=packet_n-40u;
    if(cipher_n>HYR_NET_MAX_PAYLOAD_BYTES || cap<cipher_n || (cipher_n!=0u&&plain==NULL)) return HYR_NET_BUFFER_SMALL;
    temp=(uint8_t *)malloc(cipher_n==0u?1u:cipher_n); if(temp==NULL) return HYR_NET_CRYPTO_ERROR;
    nonce_make(s->receive_prefix,seq,nonce); ctx=EVP_CIPHER_CTX_new();
    if(ctx==NULL) { free(temp); OPENSSL_cleanse(nonce,sizeof(nonce)); return HYR_NET_CRYPTO_ERROR; }
    if(EVP_DecryptInit_ex(ctx,EVP_chacha20_poly1305(),NULL,NULL,NULL)<=0) goto crypto_fail;
    if(EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_AEAD_SET_IVLEN,12,NULL)<=0) goto crypto_fail;
    if(EVP_DecryptInit_ex(ctx,NULL,NULL,s->receive_key,nonce)<=0) goto crypto_fail;
    if(EVP_DecryptUpdate(ctx,NULL,&out_len,packet,24)<=0) goto crypto_fail;
    out_len=0;
    if(cipher_n!=0u && EVP_DecryptUpdate(ctx,temp,&out_len,packet+24u,(int)cipher_n)<=0) goto crypto_fail;
    if(EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_AEAD_SET_TAG,16,(void *)(packet+24u+cipher_n))<=0) goto crypto_fail;
    if(EVP_DecryptFinal_ex(ctx,temp+(size_t)out_len,&final_len)<=0) {
        EVP_CIPHER_CTX_free(ctx); OPENSSL_cleanse(temp,cipher_n); free(temp); OPENSSL_cleanse(nonce,sizeof(nonce)); return HYR_NET_AUTH_FAILED;
    }
    if((size_t)(out_len+final_len)!=cipher_n) goto crypto_fail;
    EVP_CIPHER_CTX_free(ctx);
    if(cipher_n!=0u) memcpy(plain,temp,cipher_n);
    *written=cipher_n; replay_commit(s,seq);
    OPENSSL_cleanse(temp,cipher_n); free(temp); OPENSSL_cleanse(nonce,sizeof(nonce));
    return HYR_NET_OK;
crypto_fail:
    EVP_CIPHER_CTX_free(ctx); OPENSSL_cleanse(temp,cipher_n); free(temp); OPENSSL_cleanse(nonce,sizeof(nonce));
    return HYR_NET_CRYPTO_ERROR;
}
uint64_t hyr_net_session_next_send_sequence(const HyrNetSession *s) { return s==NULL?0u:s->next_send_sequence; }
uint64_t hyr_net_session_received_highest_sequence(const HyrNetSession *s) { return s==NULL?0u:s->received_highest_sequence; }
