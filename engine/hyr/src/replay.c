#include "hyr/hyr_replay.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#define REPLAY_VERSION UINT32_C(1)
#define REPLAY_FLAGS UINT32_C(0)
#define REPLAY_CRC_OFFSET 92u

static void put_u16(uint8_t **cursor, uint16_t value)
{
    *(*cursor)++ = (uint8_t)value;
    *(*cursor)++ = (uint8_t)(value >> 8);
}

static void put_u32(uint8_t **cursor, uint32_t value)
{
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u) {
        *(*cursor)++ = (uint8_t)(value >> shift);
    }
}

static void put_u64(uint8_t **cursor, uint64_t value)
{
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        *(*cursor)++ = (uint8_t)(value >> shift);
    }
}

static uint16_t get_u16(const uint8_t **cursor)
{
    uint16_t value = (uint16_t)((uint16_t)(*cursor)[0] |
        ((uint16_t)(*cursor)[1] << 8));
    *cursor += 2;
    return value;
}

static uint32_t get_u32(const uint8_t **cursor)
{
    uint32_t value = (uint32_t)(*cursor)[0] |
        ((uint32_t)(*cursor)[1] << 8) |
        ((uint32_t)(*cursor)[2] << 16) |
        ((uint32_t)(*cursor)[3] << 24);
    *cursor += 4;
    return value;
}

static uint64_t get_u64(const uint8_t **cursor)
{
    uint64_t value = 0u;
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        value |= (uint64_t)(*cursor)[0] << shift;
        ++(*cursor);
    }
    return value;
}

static uint32_t replay_crc32_update(uint32_t crc, const uint8_t *bytes, size_t length)
{
    size_t index;
    for (index = 0u; index < length; ++index) {
        unsigned bit;
        crc ^= bytes[index];
        for (bit = 0u; bit < 8u; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (UINT32_C(0xedb88320) & mask);
        }
    }
    return crc;
}

static uint32_t replay_crc32(const uint8_t *header, const uint8_t *payload, size_t payload_bytes)
{
    uint32_t crc = UINT32_C(0xffffffff);
    crc = replay_crc32_update(crc, header, REPLAY_CRC_OFFSET);
    crc = replay_crc32_update(crc, payload, payload_bytes);
    return ~crc;
}

static int metadata_valid(const HyrReplayMetadata *metadata)
{
    return metadata != NULL && metadata->tick_hz > 0u && metadata->tick_hz <= 1000u &&
        metadata->game_revision != 0u && metadata->runtime_revision != 0u &&
        metadata->policy_revision != 0u && metadata->world_id != 0u;
}

static int ranges_overlap(const void *left, size_t left_bytes,
    const void *right, size_t right_bytes)
{
    uintptr_t left_begin;
    uintptr_t right_begin;
    if (left_bytes == 0u || right_bytes == 0u || left == NULL || right == NULL) return 0;
    left_begin = (uintptr_t)left;
    right_begin = (uintptr_t)right;
    if (left_bytes > UINTPTR_MAX - left_begin || right_bytes > UINTPTR_MAX - right_begin) return 1;
    return left_begin < right_begin + right_bytes && right_begin < left_begin + left_bytes;
}

static int frames_valid(const HyrReplayMetadata *metadata,
    const HyrNetInputFrame *frames, size_t count)
{
    uint64_t latest_sequence[HYR_ROLLBACK_MAX_PLAYERS] = {0u};
    uint64_t previous_tick = metadata->initial_tick;
    uint32_t previous_player = 0u;
    size_t index;

    if (count > HYR_REPLAY_MAX_INPUT_FRAMES || (count != 0u && frames == NULL)) return 0;
    for (index = 0u; index < count; ++index) {
        const HyrNetInputFrame *frame = &frames[index];
        if (frame->player_id >= HYR_ROLLBACK_MAX_PLAYERS || frame->sequence == 0u ||
            frame->tick <= metadata->initial_tick ||
            frame->sequence <= latest_sequence[frame->player_id]) return 0;
        if (index > 0u && (frame->tick < previous_tick ||
            (frame->tick == previous_tick && frame->player_id <= previous_player))) return 0;
        latest_sequence[frame->player_id] = frame->sequence;
        previous_tick = frame->tick;
        previous_player = frame->player_id;
    }
    return 1;
}

static int checkpoints_valid(const HyrReplayMetadata *metadata,
    const HyrReplayCheckpoint *checkpoints, size_t count)
{
    size_t index;
    uint64_t previous_tick = metadata->initial_tick;
    if (count > HYR_REPLAY_MAX_CHECKPOINTS || (count != 0u && checkpoints == NULL)) return 0;
    for (index = 0u; index < count; ++index) {
        if (checkpoints[index].tick <= previous_tick) return 0;
        previous_tick = checkpoints[index].tick;
    }
    return 1;
}

static void encode_frame(uint8_t **cursor, const HyrNetInputFrame *frame)
{
    put_u64(cursor, frame->tick);
    put_u64(cursor, frame->sequence);
    put_u32(cursor, frame->player_id);
    put_u32(cursor, frame->buttons);
    put_u16(cursor, (uint16_t)frame->axis_x);
    put_u16(cursor, (uint16_t)frame->axis_y);
}

static void decode_frame(const uint8_t **cursor, HyrNetInputFrame *frame)
{
    uint16_t raw_x;
    uint16_t raw_y;
    int32_t signed_x;
    int32_t signed_y;
    frame->tick = get_u64(cursor);
    frame->sequence = get_u64(cursor);
    frame->player_id = get_u32(cursor);
    frame->buttons = get_u32(cursor);
    raw_x = get_u16(cursor);
    raw_y = get_u16(cursor);
    signed_x = raw_x <= INT16_MAX ? (int32_t)raw_x : (int32_t)raw_x - 65536;
    signed_y = raw_y <= INT16_MAX ? (int32_t)raw_y : (int32_t)raw_y - 65536;
    frame->axis_x = (int16_t)signed_x;
    frame->axis_y = (int16_t)signed_y;
}

HyrStatus hyr_replay_encode(
    const HyrReplayMetadata *metadata,
    const HyrNetInputFrame *frames,
    size_t frame_count,
    const HyrReplayCheckpoint *checkpoints,
    size_t checkpoint_count,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes)
{
    size_t input_bytes;
    size_t checkpoint_bytes;
    size_t payload_bytes;
    size_t total_bytes;
    uint8_t *cursor;
    uint32_t crc;
    size_t index;

    if (!metadata_valid(metadata) || output == NULL || required_bytes == NULL ||
        !frames_valid(metadata, frames, frame_count) ||
        !checkpoints_valid(metadata, checkpoints, checkpoint_count)) return HYR_INVALID;

    input_bytes = frame_count * (size_t)HYR_REPLAY_INPUT_FRAME_BYTES;
    checkpoint_bytes = checkpoint_count * (size_t)HYR_REPLAY_CHECKPOINT_BYTES;
    if (input_bytes > SIZE_MAX - checkpoint_bytes) return HYR_OVERFLOW;
    payload_bytes = input_bytes + checkpoint_bytes;
    if (payload_bytes > UINT32_MAX || payload_bytes > SIZE_MAX - HYR_REPLAY_HEADER_BYTES) {
        return HYR_OVERFLOW;
    }
    total_bytes = HYR_REPLAY_HEADER_BYTES + payload_bytes;
    if (ranges_overlap(output, total_bytes, metadata, sizeof(*metadata)) ||
        ranges_overlap(output, total_bytes, required_bytes, sizeof(*required_bytes)) ||
        ranges_overlap(output, total_bytes, frames, input_bytes) ||
        ranges_overlap(output, total_bytes, checkpoints, checkpoint_bytes) ||
        ranges_overlap(required_bytes, sizeof(*required_bytes), metadata, sizeof(*metadata)) ||
        ranges_overlap(required_bytes, sizeof(*required_bytes), frames, input_bytes) ||
        ranges_overlap(required_bytes, sizeof(*required_bytes), checkpoints, checkpoint_bytes)) return HYR_INVALID;

    *required_bytes = total_bytes;
    if (output_capacity < total_bytes) return HYR_BUFFER_SMALL;

    memset(output, 0, HYR_REPLAY_HEADER_BYTES);
    cursor = output;
    memcpy(cursor, "HYRRP1\0\0", 8u);
    cursor += 8u;
    put_u32(&cursor, REPLAY_VERSION);
    put_u32(&cursor, HYR_REPLAY_HEADER_BYTES);
    put_u32(&cursor, REPLAY_FLAGS);
    put_u32(&cursor, metadata->tick_hz);
    put_u32(&cursor, (uint32_t)frame_count);
    put_u32(&cursor, (uint32_t)checkpoint_count);
    put_u64(&cursor, metadata->game_revision);
    put_u64(&cursor, metadata->runtime_revision);
    put_u64(&cursor, metadata->policy_revision);
    put_u64(&cursor, metadata->seed);
    put_u64(&cursor, metadata->world_id);
    put_u64(&cursor, metadata->initial_tick);
    put_u64(&cursor, metadata->initial_state_hash);
    put_u32(&cursor, (uint32_t)payload_bytes);
    put_u32(&cursor, 0u);

    for (index = 0u; index < frame_count; ++index) encode_frame(&cursor, &frames[index]);
    for (index = 0u; index < checkpoint_count; ++index) {
        put_u64(&cursor, checkpoints[index].tick);
        put_u64(&cursor, checkpoints[index].state_hash);
    }
    crc = replay_crc32(output, output + HYR_REPLAY_HEADER_BYTES, payload_bytes);
    output[REPLAY_CRC_OFFSET] = (uint8_t)crc;
    output[REPLAY_CRC_OFFSET + 1u] = (uint8_t)(crc >> 8);
    output[REPLAY_CRC_OFFSET + 2u] = (uint8_t)(crc >> 16);
    output[REPLAY_CRC_OFFSET + 3u] = (uint8_t)(crc >> 24);
    return HYR_OK;
}

HyrStatus hyr_replay_decode(
    const uint8_t *encoded,
    size_t encoded_bytes,
    HyrReplayMetadata *out_metadata,
    HyrNetInputFrame *out_frames,
    size_t frame_capacity,
    size_t *out_frame_count,
    HyrReplayCheckpoint *out_checkpoints,
    size_t checkpoint_capacity,
    size_t *out_checkpoint_count)
{
    const uint8_t *cursor;
    HyrReplayMetadata metadata;
    uint32_t version;
    uint32_t header_bytes;
    uint32_t flags;
    uint32_t frame_count;
    uint32_t checkpoint_count;
    uint32_t payload_bytes;
    uint32_t stored_crc;
    size_t expected_payload;
    size_t expected_bytes;
    size_t frame_bytes;
    size_t checkpoint_bytes;
    size_t index;

    if (encoded == NULL || out_metadata == NULL || out_frame_count == NULL ||
        out_checkpoint_count == NULL || (out_frames == NULL && frame_capacity != 0u) ||
        (out_checkpoints == NULL && checkpoint_capacity != 0u)) return HYR_INVALID;
    if (encoded_bytes < HYR_REPLAY_HEADER_BYTES) return HYR_BUFFER_SMALL;
    if (memcmp(encoded, "HYRRP1\0\0", 8u) != 0) return HYR_INVALID;

    cursor = encoded + 8u;
    version = get_u32(&cursor);
    header_bytes = get_u32(&cursor);
    flags = get_u32(&cursor);
    metadata.tick_hz = get_u32(&cursor);
    frame_count = get_u32(&cursor);
    checkpoint_count = get_u32(&cursor);
    metadata.game_revision = get_u64(&cursor);
    metadata.runtime_revision = get_u64(&cursor);
    metadata.policy_revision = get_u64(&cursor);
    metadata.seed = get_u64(&cursor);
    metadata.world_id = get_u64(&cursor);
    metadata.initial_tick = get_u64(&cursor);
    metadata.initial_state_hash = get_u64(&cursor);
    payload_bytes = get_u32(&cursor);
    stored_crc = get_u32(&cursor);

    if (version != REPLAY_VERSION || header_bytes != HYR_REPLAY_HEADER_BYTES || flags != REPLAY_FLAGS ||
        frame_count > HYR_REPLAY_MAX_INPUT_FRAMES || checkpoint_count > HYR_REPLAY_MAX_CHECKPOINTS ||
        !metadata_valid(&metadata)) return HYR_INVALID;

    frame_bytes = (size_t)frame_count * HYR_REPLAY_INPUT_FRAME_BYTES;
    checkpoint_bytes = (size_t)checkpoint_count * HYR_REPLAY_CHECKPOINT_BYTES;
    if (frame_bytes > SIZE_MAX - checkpoint_bytes) return HYR_OVERFLOW;
    expected_payload = frame_bytes + checkpoint_bytes;
    if (expected_payload > UINT32_MAX || payload_bytes != expected_payload ||
        expected_payload > SIZE_MAX - HYR_REPLAY_HEADER_BYTES) return HYR_INVALID;
    expected_bytes = HYR_REPLAY_HEADER_BYTES + expected_payload;
    if (encoded_bytes != expected_bytes) return HYR_INVALID;
    if (frame_capacity > SIZE_MAX / sizeof(*out_frames) ||
        checkpoint_capacity > SIZE_MAX / sizeof(*out_checkpoints)) return HYR_OVERFLOW;
    if (ranges_overlap(out_metadata, sizeof(*out_metadata), encoded, encoded_bytes) ||
        ranges_overlap(out_frame_count, sizeof(*out_frame_count), encoded, encoded_bytes) ||
        ranges_overlap(out_checkpoint_count, sizeof(*out_checkpoint_count), encoded, encoded_bytes) ||
        ranges_overlap(out_frames, frame_capacity * sizeof(*out_frames), encoded, encoded_bytes) ||
        ranges_overlap(out_checkpoints, checkpoint_capacity * sizeof(*out_checkpoints), encoded, encoded_bytes) ||
        ranges_overlap(out_frames, frame_capacity * sizeof(*out_frames), out_checkpoints,
            checkpoint_capacity * sizeof(*out_checkpoints)) ||
        ranges_overlap(out_metadata, sizeof(*out_metadata), out_frame_count, sizeof(*out_frame_count)) ||
        ranges_overlap(out_metadata, sizeof(*out_metadata), out_checkpoint_count, sizeof(*out_checkpoint_count)) ||
        ranges_overlap(out_frame_count, sizeof(*out_frame_count), out_checkpoint_count, sizeof(*out_checkpoint_count)) ||
        ranges_overlap(out_metadata, sizeof(*out_metadata), out_frames, frame_capacity * sizeof(*out_frames)) ||
        ranges_overlap(out_metadata, sizeof(*out_metadata), out_checkpoints, checkpoint_capacity * sizeof(*out_checkpoints)) ||
        ranges_overlap(out_frame_count, sizeof(*out_frame_count), out_frames, frame_capacity * sizeof(*out_frames)) ||
        ranges_overlap(out_frame_count, sizeof(*out_frame_count), out_checkpoints, checkpoint_capacity * sizeof(*out_checkpoints)) ||
        ranges_overlap(out_checkpoint_count, sizeof(*out_checkpoint_count), out_frames, frame_capacity * sizeof(*out_frames)) ||
        ranges_overlap(out_checkpoint_count, sizeof(*out_checkpoint_count), out_checkpoints, checkpoint_capacity * sizeof(*out_checkpoints))) return HYR_INVALID;

    if (replay_crc32(encoded, encoded + HYR_REPLAY_HEADER_BYTES, expected_payload) != stored_crc) {
        return HYR_INVALID;
    }

    {
        uint64_t latest_sequence[HYR_ROLLBACK_MAX_PLAYERS] = {0u};
        uint64_t previous_tick = metadata.initial_tick;
        uint32_t previous_player = 0u;
        const uint8_t *frame_cursor = encoded + HYR_REPLAY_HEADER_BYTES;
        for (index = 0u; index < frame_count; ++index) {
            HyrNetInputFrame frame;
            decode_frame(&frame_cursor, &frame);
            if (frame.player_id >= HYR_ROLLBACK_MAX_PLAYERS || frame.sequence == 0u ||
                frame.tick <= metadata.initial_tick ||
                frame.sequence <= latest_sequence[frame.player_id] ||
                (index > 0u && (frame.tick < previous_tick ||
                 (frame.tick == previous_tick && frame.player_id <= previous_player)))) return HYR_INVALID;
            latest_sequence[frame.player_id] = frame.sequence;
            previous_tick = frame.tick;
            previous_player = frame.player_id;
        }
        previous_tick = metadata.initial_tick;
        for (index = 0u; index < checkpoint_count; ++index) {
            uint64_t tick = get_u64(&frame_cursor);
            (void)get_u64(&frame_cursor);
            if (tick <= previous_tick) return HYR_INVALID;
            previous_tick = tick;
        }
    }

    *out_frame_count = frame_count;
    *out_checkpoint_count = checkpoint_count;
    if (frame_capacity < frame_count || checkpoint_capacity < checkpoint_count) return HYR_BUFFER_SMALL;

    cursor = encoded + HYR_REPLAY_HEADER_BYTES;
    for (index = 0u; index < frame_count; ++index) decode_frame(&cursor, &out_frames[index]);
    for (index = 0u; index < checkpoint_count; ++index) {
        out_checkpoints[index].tick = get_u64(&cursor);
        out_checkpoints[index].state_hash = get_u64(&cursor);
    }
    *out_metadata = metadata;
    return HYR_OK;
}