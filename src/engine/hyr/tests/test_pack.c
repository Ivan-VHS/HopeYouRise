#include "hyr/hyr_pack.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HyrPackStatus memory_read_at(void *user_data, uint64_t offset, void *output, size_t bytes) {
    const uint8_t *source = (const uint8_t *)user_data;
    if (source == NULL || output == NULL || offset > SIZE_MAX) return HYR_PACK_INVALID;
    memcpy(output, source + (size_t)offset, bytes);
    return HYR_PACK_OK;
}

int main(void) {
    static const uint8_t repeated[] = { 'A','A','A','A','A','A','A','A','A','A','A','A','A','A','A','A' };
    static const uint8_t raw[] = { 0,1,2,3,4,5,6,7,8,9 };
    const HyrPackSource sources[] = {
        {"textures/repeated.bin", repeated, sizeof(repeated)},
        {"scenes/intro.bin", raw, sizeof(raw)}
    };
    size_t required=0u, written=0u;
    uint8_t *bytes;
    HyrPack pack;
    HyrPackStream stream;
    HyrPackEntry entry;
    uint8_t decoded[32];
    uint8_t range[5];

    assert(hyr_pack_measure(sources, 2u, &required)==HYR_PACK_OK);
    bytes=(uint8_t *)malloc(required); assert(bytes!=NULL);
    assert(hyr_pack_build(sources,2u,bytes,required,&written)==HYR_PACK_OK);
    assert(written==required);
    assert(hyr_pack_open(bytes,required,&pack)==HYR_PACK_OK);
    assert(hyr_pack_stream_open(&stream, bytes, memory_read_at, required)==HYR_PACK_OK);

    assert(hyr_pack_get_entry(&pack,"textures/repeated.bin",&entry)==HYR_PACK_OK);
    assert(entry.codec==HYR_PACK_CODEC_RLE);
    assert(hyr_pack_read(&pack,&entry,decoded,sizeof(decoded),&written)==HYR_PACK_OK);
    assert(written==sizeof(repeated)); assert(memcmp(decoded,repeated,sizeof(repeated))==0);
    assert(hyr_pack_stream_find(&stream,"textures/repeated.bin",&entry)==HYR_PACK_OK);
    assert(hyr_pack_stream_verify(&stream,&entry)==HYR_PACK_OK);
    memset(range,0,sizeof(range));
    assert(hyr_pack_stream_read_range(&stream,&entry,5u,range,sizeof(range),&written)==HYR_PACK_OK);
    assert(written==sizeof(range)); assert(memcmp(range,repeated+5u,sizeof(range))==0);
    assert(hyr_pack_read_range(&pack,&entry,4u,range,sizeof(range),&written)==HYR_PACK_OK);
    assert(written==sizeof(range)); assert(memcmp(range,repeated+4u,sizeof(range))==0);

    assert(hyr_pack_get_entry(&pack,"scenes/intro.bin",&entry)==HYR_PACK_OK);
    assert(entry.codec==HYR_PACK_CODEC_RAW);
    assert(hyr_pack_stream_find(&stream,"scenes/intro.bin",&entry)==HYR_PACK_OK);
    assert(hyr_pack_stream_verify(&stream,&entry)==HYR_PACK_OK);
    assert(hyr_pack_stream_read_range(&stream,&entry,2u,range,sizeof(range),&written)==HYR_PACK_OK);
    assert(written==sizeof(range)); assert(memcmp(range,raw+2u,sizeof(range))==0);
    assert(hyr_pack_read(&pack,&entry,decoded,sizeof(decoded),&written)==HYR_PACK_OK);
    assert(written==sizeof(raw)); assert(memcmp(decoded,raw,sizeof(raw))==0);
    assert(hyr_pack_get_entry(&pack,"../escape",&entry)==HYR_PACK_INVALID);
    assert(hyr_pack_get_entry(&pack,"missing",&entry)==HYR_PACK_NOT_FOUND);

    bytes[required-1u]^=1u;
    assert(hyr_pack_open(bytes,required,&pack)==HYR_PACK_OK);
    assert(hyr_pack_get_entry(&pack,"textures/repeated.bin",&entry)==HYR_PACK_OK);
    assert(hyr_pack_read(&pack,&entry,decoded,sizeof(decoded),&written)==HYR_PACK_CORRUPT);
    free(bytes);
    puts("HYR pack tests passed");
    return 0;
}
