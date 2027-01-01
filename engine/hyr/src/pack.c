#include "hyr/hyr_pack.h"

#include <limits.h>
#include <string.h>

#define PACK_VERSION 1u
#define PACK_MAGIC "HYRPAK1\0"
#define PACK_PATH_OFFSET 0u
#define PACK_ID_OFFSET 128u
#define PACK_DATA_OFFSET 136u
#define PACK_PACKED_SIZE_OFFSET 144u
#define PACK_RAW_SIZE_OFFSET 152u
#define PACK_CODEC_OFFSET 160u
#define PACK_CRC_OFFSET 164u

static void put_u32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void put_u64(uint8_t *p, uint64_t v) {
    put_u32(p,(uint32_t)v); put_u32(p+4,(uint32_t)(v>>32));
}
static uint32_t get_u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static uint64_t get_u64(const uint8_t *p) {
    return (uint64_t)get_u32(p) | ((uint64_t)get_u32(p+4)<<32);
}
static int add_size(size_t a, size_t b, size_t *out) {
    if (b > SIZE_MAX - a) return 0;
    *out = a + b;
    return 1;
}
static int align_size(size_t v, size_t a, size_t *out) {
    size_t r=v%a; return r==0u ? (*out=v,1) : add_size(v,a-r,out);
}
static int safe_name(const char *s, size_t *length) {
    size_t n=0u, segment=0u;
    if (s==NULL || s[0]=='\0' || s[0]=='/' || s[0]=='\\') return 0;
    while (s[n]!='\0') {
        unsigned char c=(unsigned char)s[n];
        if (c<0x20u || c==0x7fu || c=='\\' || c==':') return 0;
        if (c=='/') {
            if (segment==0u || (segment==1u && s[n-1u]=='.') ||
                (segment==2u && s[n-1u]=='.' && s[n-2u]=='.')) return 0;
            segment=0u;
        } else ++segment;
        ++n;
        if (n>=HYR_PACK_NAME_BYTES) return 0;
    }
    if (segment==0u || (segment==1u && s[n-1u]=='.') ||
        (segment==2u && s[n-1u]=='.' && s[n-2u]=='.')) return 0;
    *length=n; return 1;
}
static uint64_t asset_id(const char *name, size_t n) {
    uint64_t h=UINT64_C(14695981039346656037);
    size_t i; for(i=0;i<n;++i){h^=(uint8_t)name[i];h*=UINT64_C(1099511628211);} return h==0u?1u:h;
}
uint32_t hyr_pack_crc32(const void *bytes, size_t size) {
    const uint8_t *p=(const uint8_t *)bytes; uint32_t crc=UINT32_C(0xffffffff); size_t i; unsigned bit;
    if (bytes==NULL && size!=0u) return 0u;
    for(i=0;i<size;++i){crc^=p[i];for(bit=0;bit<8u;++bit)crc=(crc>>1)^((crc&1u)?UINT32_C(0xedb88320):0u);}
    return ~crc;
}
static size_t rle_size(const uint8_t *p, size_t n) {
    size_t i=0u, out=0u;
    while(i<n){size_t run=1u;while(i+run<n && p[i+run]==p[i] && run<255u)++run;if(out>SIZE_MAX-2u)return SIZE_MAX;out+=2u;i+=run;}
    return out;
}
static size_t rle_write(const uint8_t *p, size_t n, uint8_t *out) {
    size_t i=0u,o=0u;
    while(i<n){size_t run=1u;while(i+run<n&&p[i+run]==p[i]&&run<255u)++run;out[o++]=(uint8_t)run;out[o++]=p[i];i+=run;}
    return o;
}
static int source_order(const HyrPackSource *s, size_t count, size_t order[HYR_PACK_MAX_ASSETS]) {
    size_t i,j,ni; size_t lengths[HYR_PACK_MAX_ASSETS]; uint64_t ids[HYR_PACK_MAX_ASSETS];
    if(count>HYR_PACK_MAX_ASSETS || (count!=0u && s==NULL)) return 0;
    for(i=0u;i<count;++i){
        if(!safe_name(s[i].name,&ni) || (s[i].size!=0u && s[i].bytes==NULL)) return 0;
        lengths[i]=ni;ids[i]=asset_id(s[i].name,ni);order[i]=i;
        for(j=0u;j<i;++j)if(ids[j]==ids[i] || (lengths[j]==ni && memcmp(s[j].name,s[i].name,ni)==0))return 0;
    }
    for(i=1u;i<count;++i){size_t v=order[i];j=i;while(j>0u&&strcmp(s[order[j-1u]].name,s[v].name)>0){order[j]=order[j-1u];--j;}order[j]=v;}
    return 1;
}
static HyrPackStatus measure_ordered(const HyrPackSource *s,size_t count,const size_t order[HYR_PACK_MAX_ASSETS],size_t *required) {
    size_t cursor, i, packed, aligned;
    if(required==NULL)return HYR_PACK_INVALID;
    if(count>(SIZE_MAX-HYR_PACK_HEADER_BYTES)/HYR_PACK_ENTRY_BYTES)return HYR_PACK_OVERFLOW;
    cursor=HYR_PACK_HEADER_BYTES+count*HYR_PACK_ENTRY_BYTES;
    if(!align_size(cursor,HYR_PACK_ALIGNMENT,&cursor))return HYR_PACK_OVERFLOW;
    for(i=0u;i<count;++i){const HyrPackSource *a=&s[order[i]];const uint8_t *p=(const uint8_t *)a->bytes;packed=rle_size(p,a->size);if(packed>=a->size)packed=a->size;if(!align_size(cursor,HYR_PACK_ALIGNMENT,&aligned)||!add_size(aligned,packed,&cursor))return HYR_PACK_OVERFLOW;}
    *required=cursor;return HYR_PACK_OK;
}
HyrPackStatus hyr_pack_measure(const HyrPackSource *s,size_t count,size_t *required){size_t order[HYR_PACK_MAX_ASSETS];if(!source_order(s,count,order))return HYR_PACK_INVALID;return measure_ordered(s,count,order,required);}
HyrPackStatus hyr_pack_build(const HyrPackSource *s,size_t count,uint8_t *out,size_t cap,size_t *required){
    size_t order[HYR_PACK_MAX_ASSETS],need,cursor,i,packed;uint8_t *e;HyrPackStatus st;
    if(required==NULL || (out==NULL && cap!=0u))return HYR_PACK_INVALID;
    if(!source_order(s,count,order))return HYR_PACK_INVALID;
    st=measure_ordered(s,count,order,&need);if(st!=HYR_PACK_OK)return st;*required=need;
    if(out==NULL || cap<need)return HYR_PACK_BUFFER_SMALL;
    memset(out,0,need);memcpy(out,PACK_MAGIC,8u);put_u32(out+8u,PACK_VERSION);put_u32(out+12u,(uint32_t)count);put_u64(out+16u,HYR_PACK_HEADER_BYTES);put_u64(out+24u,(uint64_t)(HYR_PACK_HEADER_BYTES+count*HYR_PACK_ENTRY_BYTES));
    cursor=HYR_PACK_HEADER_BYTES+count*HYR_PACK_ENTRY_BYTES;align_size(cursor,HYR_PACK_ALIGNMENT,&cursor);
    for(i=0u;i<count;++i){const HyrPackSource *a=&s[order[i]];const uint8_t *p=(const uint8_t *)a->bytes;size_t name_len;size_t rle=rle_size(p,a->size);uint32_t codec=(rle<a->size)?HYR_PACK_CODEC_RLE:HYR_PACK_CODEC_RAW;
        packed=(codec==HYR_PACK_CODEC_RLE)?rle:a->size;align_size(cursor,HYR_PACK_ALIGNMENT,&cursor);e=out+HYR_PACK_HEADER_BYTES+i*HYR_PACK_ENTRY_BYTES;
        safe_name(a->name,&name_len);memcpy(e+PACK_PATH_OFFSET,a->name,name_len);put_u64(e+PACK_ID_OFFSET,asset_id(a->name,name_len));put_u64(e+PACK_DATA_OFFSET,(uint64_t)cursor);put_u64(e+PACK_PACKED_SIZE_OFFSET,(uint64_t)packed);put_u64(e+PACK_RAW_SIZE_OFFSET,(uint64_t)a->size);put_u32(e+PACK_CODEC_OFFSET,codec);put_u32(e+PACK_CRC_OFFSET, hyr_pack_crc32(a->bytes,a->size));
        if(codec==HYR_PACK_CODEC_RLE)rle_write(p,a->size,out+cursor);else if(a->size!=0u)memcpy(out+cursor,p,a->size);
        cursor+=packed;
    }
    return HYR_PACK_OK;
}
static HyrPackStatus decode_entry(const HyrPack *p,const HyrPackEntry *e,uint64_t skip,uint8_t *dst,size_t want,size_t *written,int verify_crc){
    const uint8_t *src;size_t out=0u;uint64_t raw_pos=0u;uint32_t crc=UINT32_C(0xffffffff);size_t i;unsigned bit;
    if(written!=NULL)*written=0u;
    if(p==NULL||e==NULL||p->bytes==NULL||skip>e->raw_size||want>e->raw_size-skip||(want!=0u&&dst==NULL))return HYR_PACK_INVALID;
    src=p->bytes+(size_t)e->offset;
    if(e->codec==HYR_PACK_CODEC_RAW){if(e->packed_size!=e->raw_size)return HYR_PACK_CORRUPT;if(want!=0u)memcpy(dst,src+(size_t)skip,want);if(written!=NULL)*written=want;
        if(verify_crc){for(i=0u;i<(size_t)e->raw_size;++i){crc^=src[i];for(bit=0;bit<8u;++bit)crc=(crc>>1)^((crc&1u)?UINT32_C(0xedb88320):0u);}if((~crc)!=e->crc32)return HYR_PACK_CORRUPT;}return HYR_PACK_OK;}
    if(e->codec!=HYR_PACK_CODEC_RLE || (e->packed_size%2u)!=0u)return HYR_PACK_CORRUPT;
    for(i=0u;i<(size_t)e->packed_size;i+=2u){uint32_t run=src[i];uint8_t value=src[i+1u];uint32_t k;if(run==0u||raw_pos+run>e->raw_size)return HYR_PACK_CORRUPT;
        if(verify_crc){for(k=0u;k<run;++k){crc^=value;for(bit=0;bit<8u;++bit)crc=(crc>>1)^((crc&1u)?UINT32_C(0xedb88320):0u);}}
        for(k=0u;k<run;++k){if(raw_pos>=skip&&raw_pos<skip+want)dst[out++]=value;++raw_pos;}
    }
    if(raw_pos!=e->raw_size || (verify_crc&&(~crc)!=e->crc32))return HYR_PACK_CORRUPT;
    if (written != NULL) *written = out;
    return HYR_PACK_OK;
}
HyrPackStatus hyr_pack_open(const uint8_t *b,size_t n,HyrPack *out){
    uint32_t count,i,j;uint64_t toc,data;size_t table_end;
    if(b==NULL||out==NULL||n<HYR_PACK_HEADER_BYTES)return HYR_PACK_INVALID;
    if(memcmp(b,PACK_MAGIC,8u)!=0||get_u32(b+8u)!=PACK_VERSION)return HYR_PACK_CORRUPT;
    count=get_u32(b+12u);toc=get_u64(b+16u);data=get_u64(b+24u);
    if(count>HYR_PACK_MAX_ASSETS||toc!=HYR_PACK_HEADER_BYTES)return HYR_PACK_CORRUPT;
    table_end=HYR_PACK_HEADER_BYTES+(size_t)count*HYR_PACK_ENTRY_BYTES;
    if(data<table_end||data>n)return HYR_PACK_CORRUPT;
    for(i=0u;i<count;++i){const uint8_t *e=b+(size_t)toc+(size_t)i*HYR_PACK_ENTRY_BYTES;const char *name=(const char *)e;size_t len=0u;uint64_t id=get_u64(e+PACK_ID_OFFSET),off=get_u64(e+PACK_DATA_OFFSET),ps=get_u64(e+PACK_PACKED_SIZE_OFFSET),rs=get_u64(e+PACK_RAW_SIZE_OFFSET);uint32_t codec=get_u32(e+PACK_CODEC_OFFSET);
        while(len<HYR_PACK_NAME_BYTES&&name[len]!='\0')++len;
        if(len==0u||len>=HYR_PACK_NAME_BYTES||!safe_name(name,&len)||id!=asset_id(name,len)||off<data||off>n||ps>n-off||(codec!=HYR_PACK_CODEC_RAW&&codec!=HYR_PACK_CODEC_RLE))return HYR_PACK_CORRUPT;
        if(codec==HYR_PACK_CODEC_RAW&&ps!=rs)return HYR_PACK_CORRUPT;
        if(codec==HYR_PACK_CODEC_RLE&&(ps%2u)!=0u)return HYR_PACK_CORRUPT;
        if(codec==HYR_PACK_CODEC_RLE&&ps/2u>rs)return HYR_PACK_CORRUPT;
        for(j=0u;j<i;++j){const uint8_t *o=b+(size_t)toc+(size_t)j*HYR_PACK_ENTRY_BYTES;const char *on=(const char *)o;uint64_t oid=get_u64(o+PACK_ID_OFFSET),oo=get_u64(o+PACK_DATA_OFFSET),ops=get_u64(o+PACK_PACKED_SIZE_OFFSET);
            if(id==oid||strcmp(name,on)==0)return HYR_PACK_CORRUPT;
            if(ps!=0u&&ops!=0u&&off<oo+ops&&oo<off+ps)return HYR_PACK_CORRUPT;
        }
    }
    out->bytes=b;out->size=n;out->asset_count=count;out->toc_offset=toc;out->data_offset=data;return HYR_PACK_OK;
}
HyrPackStatus hyr_pack_get_entry(const HyrPack *p,const char *name,HyrPackEntry *out){
    size_t len;uint32_t i;if(p==NULL||p->bytes==NULL||out==NULL||!safe_name(name,&len))return HYR_PACK_INVALID;
    for(i=0u;i<p->asset_count;++i){const uint8_t *e=p->bytes+(size_t)p->toc_offset+(size_t)i*HYR_PACK_ENTRY_BYTES;if(strlen((const char *)e)==len&&memcmp(e,name,len)==0){memset(out,0,sizeof(*out));memcpy(out->name,e,len);out->asset_id=get_u64(e+PACK_ID_OFFSET);out->offset=get_u64(e+PACK_DATA_OFFSET);out->packed_size=get_u64(e+PACK_PACKED_SIZE_OFFSET);out->raw_size=get_u64(e+PACK_RAW_SIZE_OFFSET);out->codec=get_u32(e+PACK_CODEC_OFFSET);out->crc32=get_u32(e+PACK_CRC_OFFSET);return HYR_PACK_OK;}}
    return HYR_PACK_NOT_FOUND;
}
HyrPackStatus hyr_pack_read(const HyrPack *p,const HyrPackEntry *e,void *out,size_t cap,size_t *written){
    if(written!=NULL)*written=0u;if(p==NULL||e==NULL)return HYR_PACK_INVALID;if(e->raw_size>SIZE_MAX)return HYR_PACK_OVERFLOW;if(cap<(size_t)e->raw_size)return HYR_PACK_BUFFER_SMALL;
    return decode_entry(p,e,0u,(uint8_t *)out,(size_t)e->raw_size,written,1);
}
HyrPackStatus hyr_pack_read_range(const HyrPack *p,const HyrPackEntry *e,uint64_t off,void *out,size_t len,size_t *written){
    if (written != NULL) *written = 0u;
    if (p == NULL || e == NULL) return HYR_PACK_INVALID;
    if (off > e->raw_size || len > e->raw_size - off) return HYR_PACK_INVALID;
    return decode_entry(p, e, off, (uint8_t *)out, len, written, 1);
}

HyrPackStatus hyr_pack_stream_open(
    HyrPackStream *stream, void *user_data, HyrPackReadAtFn read_at, uint64_t file_size) {
    uint8_t header[HYR_PACK_HEADER_BYTES];
    uint8_t table[HYR_PACK_MAX_ASSETS * HYR_PACK_ENTRY_BYTES];
    uint32_t count, i, j;
    uint64_t toc, data;
    size_t table_bytes;
    if (stream == NULL || read_at == NULL || file_size < HYR_PACK_HEADER_BYTES) return HYR_PACK_INVALID;
    if (read_at(user_data, 0u, header, sizeof(header)) != HYR_PACK_OK) return HYR_PACK_CORRUPT;
    if (memcmp(header, PACK_MAGIC, 8u) != 0 || get_u32(header + 8u) != PACK_VERSION) return HYR_PACK_CORRUPT;
    count = get_u32(header + 12u);
    toc = get_u64(header + 16u);
    data = get_u64(header + 24u);
    if (count > HYR_PACK_MAX_ASSETS || toc != HYR_PACK_HEADER_BYTES) return HYR_PACK_CORRUPT;
    table_bytes = (size_t)count * HYR_PACK_ENTRY_BYTES;
    if (data < (uint64_t)(HYR_PACK_HEADER_BYTES + table_bytes) || data > file_size) return HYR_PACK_CORRUPT;
    if (table_bytes != 0u && read_at(user_data, toc, table, table_bytes) != HYR_PACK_OK) return HYR_PACK_CORRUPT;

    memset(stream, 0, sizeof(*stream));
    stream->user_data = user_data;
    stream->read_at = read_at;
    stream->file_size = file_size;
    stream->asset_count = count;
    for (i = 0u; i < count; ++i) {
        const uint8_t *encoded = table + (size_t)i * HYR_PACK_ENTRY_BYTES;
        HyrPackEntry *entry = &stream->entries[i];
        size_t name_length = 0u;
        while (name_length < HYR_PACK_NAME_BYTES && encoded[name_length] != 0u) ++name_length;
        if (name_length == 0u || name_length >= HYR_PACK_NAME_BYTES) return HYR_PACK_CORRUPT;
        memcpy(entry->name, encoded, name_length);
        if (!safe_name(entry->name, &name_length)) return HYR_PACK_CORRUPT;
        entry->asset_id = get_u64(encoded + PACK_ID_OFFSET);
        entry->offset = get_u64(encoded + PACK_DATA_OFFSET);
        entry->packed_size = get_u64(encoded + PACK_PACKED_SIZE_OFFSET);
        entry->raw_size = get_u64(encoded + PACK_RAW_SIZE_OFFSET);
        entry->codec = get_u32(encoded + PACK_CODEC_OFFSET);
        entry->crc32 = get_u32(encoded + PACK_CRC_OFFSET);
        if (entry->asset_id != asset_id(entry->name, name_length) ||
            entry->offset < data || entry->offset > file_size ||
            entry->packed_size > file_size - entry->offset ||
            (entry->codec != HYR_PACK_CODEC_RAW && entry->codec != HYR_PACK_CODEC_RLE)) return HYR_PACK_CORRUPT;
        if (entry->codec == HYR_PACK_CODEC_RAW && entry->packed_size != entry->raw_size) return HYR_PACK_CORRUPT;
        if (entry->codec == HYR_PACK_CODEC_RLE &&
            ((entry->packed_size & 1u) != 0u || entry->packed_size / 2u > entry->raw_size)) return HYR_PACK_CORRUPT;
        for (j = 0u; j < i; ++j) {
            const HyrPackEntry *previous = &stream->entries[j];
            if (entry->asset_id == previous->asset_id || strcmp(entry->name, previous->name) == 0) return HYR_PACK_CORRUPT;
            if (entry->packed_size != 0u && previous->packed_size != 0u &&
                entry->offset < previous->offset + previous->packed_size &&
                previous->offset < entry->offset + entry->packed_size) return HYR_PACK_CORRUPT;
        }
    }
    return HYR_PACK_OK;
}

HyrPackStatus hyr_pack_stream_find(
    const HyrPackStream *stream, const char *name, HyrPackEntry *out_entry) {
    size_t name_length;
    uint32_t i;
    if (stream == NULL || stream->read_at == NULL || out_entry == NULL || !safe_name(name, &name_length)) return HYR_PACK_INVALID;
    for (i = 0u; i < stream->asset_count; ++i) {
        if (strlen(stream->entries[i].name) == name_length &&
            memcmp(stream->entries[i].name, name, name_length) == 0) {
            *out_entry = stream->entries[i];
            return HYR_PACK_OK;
        }
    }
    return HYR_PACK_NOT_FOUND;
}

HyrPackStatus hyr_pack_stream_read_range(
    const HyrPackStream *stream, const HyrPackEntry *entry,
    uint64_t offset, void *output, size_t length, size_t *written_bytes) {
    uint8_t scratch[4096];
    size_t written = 0u;
    uint64_t raw_position = 0u;
    uint64_t packed_position = 0u;
    if (written_bytes != NULL) *written_bytes = 0u;
    if (stream == NULL || stream->read_at == NULL || entry == NULL ||
        offset > entry->raw_size || (uint64_t)length > entry->raw_size - offset ||
        (length != 0u && output == NULL)) return HYR_PACK_INVALID;
    if (length == 0u) return HYR_PACK_OK;
    if (entry->codec == HYR_PACK_CODEC_RAW) {
        HyrPackStatus status = stream->read_at(stream->user_data, entry->offset + offset, output, length);
        if (status != HYR_PACK_OK) return status;
        if (written_bytes != NULL) *written_bytes = length;
        return HYR_PACK_OK;
    }
    if (entry->codec != HYR_PACK_CODEC_RLE || (entry->packed_size & 1u) != 0u) return HYR_PACK_CORRUPT;
    while (packed_position < entry->packed_size) {
        size_t chunk = (size_t)(entry->packed_size - packed_position);
        size_t i;
        if (chunk > sizeof(scratch)) chunk = sizeof(scratch);
        chunk &= ~(size_t)1u;
        if (chunk == 0u || stream->read_at(stream->user_data, entry->offset + packed_position, scratch, chunk) != HYR_PACK_OK) return HYR_PACK_CORRUPT;
        for (i = 0u; i < chunk; i += 2u) {
            uint64_t run_start = raw_position;
            uint64_t run_end;
            uint8_t run = scratch[i];
            uint8_t value = scratch[i + 1u];
            uint64_t copy_start, copy_end;
            if (run == 0u || raw_position > entry->raw_size || run > entry->raw_size - raw_position) return HYR_PACK_CORRUPT;
            run_end = run_start + run;
            copy_start = run_start > offset ? run_start : offset;
            copy_end = run_end < offset + (uint64_t)length ? run_end : offset + (uint64_t)length;
            if (copy_end > copy_start) {
                size_t count = (size_t)(copy_end - copy_start);
                memset((uint8_t *)output + written, value, count);
                written += count;
            }
            raw_position = run_end;
        }
        packed_position += chunk;
        if (written == length) break;
    }
    if (written != length) return HYR_PACK_CORRUPT;
    if (written_bytes != NULL) *written_bytes = written;
    return HYR_PACK_OK;
}

HyrPackStatus hyr_pack_stream_verify(
    const HyrPackStream *stream, const HyrPackEntry *entry) {
    uint8_t scratch[4096];
    uint32_t crc = UINT32_C(0xffffffff);
    uint64_t raw_position = 0u;
    uint64_t packed_position = 0u;
    unsigned bit;
    size_t i;
    if (stream == NULL || stream->read_at == NULL || entry == NULL) return HYR_PACK_INVALID;
    if (entry->codec == HYR_PACK_CODEC_RAW) {
        while (raw_position < entry->raw_size) {
            size_t chunk = (size_t)(entry->raw_size - raw_position);
            if (chunk > sizeof(scratch)) chunk = sizeof(scratch);
            if (stream->read_at(stream->user_data, entry->offset + raw_position, scratch, chunk) != HYR_PACK_OK) return HYR_PACK_CORRUPT;
            for (i = 0u; i < chunk; ++i) {
                crc ^= scratch[i];
                for (bit = 0u; bit < 8u; ++bit) crc = (crc >> 1) ^ ((crc & 1u) ? UINT32_C(0xedb88320) : 0u);
            }
            raw_position += chunk;
        }
    } else if (entry->codec == HYR_PACK_CODEC_RLE) {
        while (packed_position < entry->packed_size) {
            size_t chunk = (size_t)(entry->packed_size - packed_position);
            if (chunk > sizeof(scratch)) chunk = sizeof(scratch);
            chunk &= ~(size_t)1u;
            if (chunk == 0u || stream->read_at(stream->user_data, entry->offset + packed_position, scratch, chunk) != HYR_PACK_OK) return HYR_PACK_CORRUPT;
            for (i = 0u; i < chunk; i += 2u) {
                uint32_t run = scratch[i];
                uint32_t k;
                if (run == 0u || raw_position > entry->raw_size || run > entry->raw_size - raw_position) return HYR_PACK_CORRUPT;
                for (k = 0u; k < run; ++k) {
                    crc ^= scratch[i + 1u];
                    for (bit = 0u; bit < 8u; ++bit) crc = (crc >> 1) ^ ((crc & 1u) ? UINT32_C(0xedb88320) : 0u);
                }
                raw_position += run;
            }
            packed_position += chunk;
        }
    } else {
        return HYR_PACK_CORRUPT;
    }
    if (raw_position != entry->raw_size || (~crc) != entry->crc32) return HYR_PACK_CORRUPT;
    return HYR_PACK_OK;
}
