#ifndef HYR_PACK_H
#define HYR_PACK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_PACK_MAX_ASSETS 256u
#define HYR_PACK_NAME_BYTES 128u
#define HYR_PACK_HEADER_BYTES 32u
#define HYR_PACK_ENTRY_BYTES 168u
#define HYR_PACK_ALIGNMENT 16u
#define HYR_PACK_CODEC_RAW 0u
#define HYR_PACK_CODEC_RLE 1u

typedef enum HyrPackStatus {
    HYR_PACK_OK = 0,
    HYR_PACK_INVALID,
    HYR_PACK_CAPACITY,
    HYR_PACK_NOT_FOUND,
    HYR_PACK_CORRUPT,
    HYR_PACK_BUFFER_SMALL,
    HYR_PACK_OVERFLOW
} HyrPackStatus;

typedef struct HyrPackSource {
    const char *name;
    const void *bytes;
    size_t size;
} HyrPackSource;

typedef struct HyrPackEntry {
    char name[HYR_PACK_NAME_BYTES];
    uint64_t asset_id;
    uint64_t offset;
    uint64_t packed_size;
    uint64_t raw_size;
    uint32_t codec;
    uint32_t crc32;
} HyrPackEntry;

typedef struct HyrPack {
    const uint8_t *bytes;
    size_t size;
    uint32_t asset_count;
    uint64_t toc_offset;
    uint64_t data_offset;
} HyrPack;

typedef HyrPackStatus (*HyrPackReadAtFn)(
    void *user_data, uint64_t offset, void *output, size_t bytes);

typedef struct HyrPackStream {
    void *user_data;
    HyrPackReadAtFn read_at;
    uint64_t file_size;
    uint32_t asset_count;
    HyrPackEntry entries[HYR_PACK_MAX_ASSETS];
} HyrPackStream;

/* Deterministic cooker. Source names are sorted lexicographically; unsafe or
 * duplicate paths are rejected. RLE is selected only when it saves space. */
HyrPackStatus hyr_pack_measure(
    const HyrPackSource *sources, size_t source_count, size_t *required_bytes);
HyrPackStatus hyr_pack_build(
    const HyrPackSource *sources, size_t source_count,
    uint8_t *output, size_t output_capacity, size_t *required_bytes);

/* Open validates the complete directory, all ranges, duplicate IDs/names,
 * canonical paths and overlapping payloads before exposing any entry. */
HyrPackStatus hyr_pack_open(const uint8_t *bytes, size_t size, HyrPack *out_pack);
HyrPackStatus hyr_pack_get_entry(const HyrPack *pack, const char *name, HyrPackEntry *out_entry);
HyrPackStatus hyr_pack_read(
    const HyrPack *pack, const HyrPackEntry *entry,
    void *output, size_t output_capacity, size_t *written_bytes);

/* Range reads support bounded streaming without materializing a whole asset.
 * The requested range is [offset, offset + length) in the decoded asset. */
HyrPackStatus hyr_pack_read_range(
    const HyrPack *pack, const HyrPackEntry *entry,
    uint64_t offset, void *output, size_t length, size_t *written_bytes);

/* File-backed stream. read_at must fill the entire requested range or return
 * an error. Open reads only the header and directory; payload data is fetched
 * lazily. The stream object owns its bounded index and no payload allocation. */
HyrPackStatus hyr_pack_stream_open(
    HyrPackStream *stream, void *user_data, HyrPackReadAtFn read_at, uint64_t file_size);
HyrPackStatus hyr_pack_stream_find(
    const HyrPackStream *stream, const char *name, HyrPackEntry *out_entry);
HyrPackStatus hyr_pack_stream_read_range(
    const HyrPackStream *stream, const HyrPackEntry *entry,
    uint64_t offset, void *output, size_t length, size_t *written_bytes);
HyrPackStatus hyr_pack_stream_verify(
    const HyrPackStream *stream, const HyrPackEntry *entry);

uint32_t hyr_pack_crc32(const void *bytes, size_t size);

#ifdef __cplusplus
}
#endif
#endif
