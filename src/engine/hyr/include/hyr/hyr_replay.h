#ifndef HYR_REPLAY_H
#define HYR_REPLAY_H

#include "hyr/hyr_rollback.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_REPLAY_MAX_INPUT_FRAMES 65536u
#define HYR_REPLAY_MAX_CHECKPOINTS 65536u
#define HYR_REPLAY_HEADER_BYTES 96u
#define HYR_REPLAY_CHECKPOINT_BYTES 16u
#define HYR_REPLAY_INPUT_FRAME_BYTES 28u
#define HYR_REPLAY_MAX_BYTES (HYR_REPLAY_HEADER_BYTES + \
    (size_t)HYR_REPLAY_MAX_INPUT_FRAMES * HYR_REPLAY_INPUT_FRAME_BYTES + \
    (size_t)HYR_REPLAY_MAX_CHECKPOINTS * HYR_REPLAY_CHECKPOINT_BYTES)

typedef struct HyrReplayMetadata {
    uint32_t tick_hz;
    uint64_t game_revision;
    uint64_t runtime_revision;
    uint64_t policy_revision;
    uint64_t seed;
    uint64_t world_id;
    uint64_t initial_tick;
    uint64_t initial_state_hash;
} HyrReplayMetadata;

typedef struct HyrReplayCheckpoint {
    uint64_t tick;
    uint64_t state_hash;
} HyrReplayCheckpoint;

/*
 * HYRRP1 is a bounded, little-endian replay envelope. CRC32 protects against
 * accidental corruption only; it is not authentication or anti-cheat proof.
 * Input frames are sorted by (tick, player_id), with strictly increasing
 * per-player sequences. Checkpoints are strictly increasing by tick.
 *
 * On HYR_BUFFER_SMALL, encode writes only required_bytes. Decode writes only
 * the required counts; metadata and arrays are changed only after full
 * validation and sufficient output capacity.
 */
HyrStatus hyr_replay_encode(
    const HyrReplayMetadata *metadata,
    const HyrNetInputFrame *frames,
    size_t frame_count,
    const HyrReplayCheckpoint *checkpoints,
    size_t checkpoint_count,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes);

HyrStatus hyr_replay_decode(
    const uint8_t *encoded,
    size_t encoded_bytes,
    HyrReplayMetadata *out_metadata,
    HyrNetInputFrame *out_frames,
    size_t frame_capacity,
    size_t *out_frame_count,
    HyrReplayCheckpoint *out_checkpoints,
    size_t checkpoint_capacity,
    size_t *out_checkpoint_count);

#ifdef __cplusplus
}
#endif
#endif