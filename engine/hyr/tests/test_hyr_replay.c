#include "hyr/hyr_replay.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_round_trip_and_canonical_header(void)
{
    const HyrReplayMetadata metadata = {
        60u, UINT64_C(0x101), UINT64_C(0x202), UINT64_C(0x303),
        UINT64_C(0x44556677), UINT64_C(0x1234), 10u, UINT64_C(0xaabbccdd)
    };
    const HyrNetInputFrame frames[] = {
        {11u, 1u, 0u, UINT32_C(0x10), -32768, 32767},
        {11u, 1u, 1u, UINT32_C(0x20), 0, 1200},
        {12u, 2u, 0u, UINT32_C(0x40), -12, 34},
        {12u, 2u, 1u, UINT32_C(0x80), 56, -78}
    };
    const HyrReplayCheckpoint checkpoints[] = {
        {12u, UINT64_C(0x1111222233334444)},
        {20u, UINT64_C(0x5555666677778888)}
    };
    uint8_t encoded[HYR_REPLAY_HEADER_BYTES + 4u * HYR_REPLAY_INPUT_FRAME_BYTES +
        2u * HYR_REPLAY_CHECKPOINT_BYTES];
    HyrReplayMetadata decoded_metadata;
    HyrNetInputFrame decoded_frames[4];
    HyrReplayCheckpoint decoded_checkpoints[2];
    size_t required = 0u;
    size_t frame_count = 0u;
    size_t checkpoint_count = 0u;

    assert(hyr_replay_encode(&metadata, frames, 4u, checkpoints, 2u,
        encoded, sizeof(encoded), &required) == HYR_OK);
    assert(required == sizeof(encoded));
    assert(memcmp(encoded, "HYRRP1\0\0", 8u) == 0);
    assert(encoded[8] == 1u && encoded[9] == 0u && encoded[10] == 0u && encoded[11] == 0u);
    assert(encoded[12] == HYR_REPLAY_HEADER_BYTES && encoded[13] == 0u);

    memset(&decoded_metadata, 0, sizeof(decoded_metadata));
    memset(decoded_frames, 0, sizeof(decoded_frames));
    memset(decoded_checkpoints, 0, sizeof(decoded_checkpoints));
    assert(hyr_replay_decode(encoded, sizeof(encoded), &decoded_metadata,
        decoded_frames, 4u, &frame_count, decoded_checkpoints, 2u,
        &checkpoint_count) == HYR_OK);
    assert(frame_count == 4u && checkpoint_count == 2u);
    assert(decoded_metadata.tick_hz == metadata.tick_hz);
    assert(decoded_metadata.game_revision == metadata.game_revision);
    assert(decoded_metadata.runtime_revision == metadata.runtime_revision);
    assert(decoded_metadata.policy_revision == metadata.policy_revision);
    assert(decoded_metadata.seed == metadata.seed);
    assert(decoded_metadata.world_id == metadata.world_id);
    assert(decoded_metadata.initial_tick == metadata.initial_tick);
    assert(decoded_metadata.initial_state_hash == metadata.initial_state_hash);
    for (size_t index = 0u; index < 4u; ++index) {
        assert(decoded_frames[index].tick == frames[index].tick);
        assert(decoded_frames[index].sequence == frames[index].sequence);
        assert(decoded_frames[index].player_id == frames[index].player_id);
        assert(decoded_frames[index].buttons == frames[index].buttons);
        assert(decoded_frames[index].axis_x == frames[index].axis_x);
        assert(decoded_frames[index].axis_y == frames[index].axis_y);
    }
    for (size_t index = 0u; index < 2u; ++index) {
        assert(decoded_checkpoints[index].tick == checkpoints[index].tick);
        assert(decoded_checkpoints[index].state_hash == checkpoints[index].state_hash);
    }
}

static void test_bounds_and_no_partial_output(void)
{
    const HyrReplayMetadata metadata = {120u, 1u, 2u, 3u, 0u, 4u, 0u, 5u};
    const HyrNetInputFrame frame = {1u, 1u, 0u, 1u, 100, -100};
    const HyrReplayCheckpoint checkpoint = {1u, UINT64_C(0xabcdef)};
    uint8_t encoded[HYR_REPLAY_HEADER_BYTES + HYR_REPLAY_INPUT_FRAME_BYTES +
        HYR_REPLAY_CHECKPOINT_BYTES];
    uint8_t untouched[sizeof(encoded)];
    HyrReplayMetadata output_metadata = {77u, 77u, 77u, 77u, 77u, 77u, 77u, 77u};
    HyrReplayMetadata original_metadata = output_metadata;
    HyrNetInputFrame output_frame = {77u, 77u, 77u, 77u, 77, 77};
    HyrNetInputFrame original_frame = output_frame;
    HyrReplayCheckpoint output_checkpoint = {77u, 77u};
    HyrReplayCheckpoint original_checkpoint = output_checkpoint;
    size_t required = 0u;
    size_t frame_count = 999u;
    size_t checkpoint_count = 999u;

    memset(encoded, 0xa5, sizeof(encoded));
    memcpy(untouched, encoded, sizeof(encoded));
    assert(hyr_replay_encode(&metadata, &frame, 1u, &checkpoint, 1u,
        encoded, sizeof(encoded) - 1u, &required) == HYR_BUFFER_SMALL);
    assert(required == sizeof(encoded));
    assert(memcmp(encoded, untouched, sizeof(encoded)) == 0);

    assert(hyr_replay_encode(&metadata, &frame, 1u, &checkpoint, 1u,
        encoded, sizeof(encoded), &required) == HYR_OK);
    assert(hyr_replay_decode(encoded, sizeof(encoded), &output_metadata,
        &output_frame, 0u, &frame_count, &output_checkpoint, 1u,
        &checkpoint_count) == HYR_BUFFER_SMALL);
    assert(frame_count == 1u && checkpoint_count == 1u);
    assert(output_metadata.tick_hz == original_metadata.tick_hz);
    assert(output_metadata.game_revision == original_metadata.game_revision);
    assert(output_metadata.runtime_revision == original_metadata.runtime_revision);
    assert(output_metadata.policy_revision == original_metadata.policy_revision);
    assert(output_metadata.seed == original_metadata.seed);
    assert(output_metadata.world_id == original_metadata.world_id);
    assert(output_metadata.initial_tick == original_metadata.initial_tick);
    assert(output_metadata.initial_state_hash == original_metadata.initial_state_hash);
    assert(output_frame.tick == original_frame.tick);
    assert(output_frame.sequence == original_frame.sequence);
    assert(output_frame.player_id == original_frame.player_id);
    assert(output_frame.buttons == original_frame.buttons);
    assert(output_frame.axis_x == original_frame.axis_x);
    assert(output_frame.axis_y == original_frame.axis_y);
    assert(output_checkpoint.tick == original_checkpoint.tick);
    assert(output_checkpoint.state_hash == original_checkpoint.state_hash);

    assert(hyr_replay_decode(encoded, sizeof(encoded) - 1u, &output_metadata,
        &output_frame, 1u, &frame_count, &output_checkpoint, 1u,
        &checkpoint_count) == HYR_INVALID);
    assert(output_metadata.initial_state_hash == original_metadata.initial_state_hash);
}

static void test_corruption_version_and_bad_metadata(void)
{
    const HyrReplayMetadata metadata = {60u, 1u, 2u, 3u, 4u, 5u, 0u, 6u};
    const HyrNetInputFrame frame = {1u, 1u, 0u, 1u, 0, 0};
    uint8_t encoded[HYR_REPLAY_HEADER_BYTES + HYR_REPLAY_INPUT_FRAME_BYTES];
    HyrReplayMetadata out_metadata;
    HyrNetInputFrame out_frame;
    size_t frame_count = 0u;
    size_t checkpoint_count = 0u;
    size_t required = 0u;

    assert(hyr_replay_encode(&metadata, &frame, 1u, NULL, 0u,
        encoded, sizeof(encoded), &required) == HYR_OK);
    encoded[HYR_REPLAY_HEADER_BYTES + 3u] ^= UINT8_C(0x80);
    assert(hyr_replay_decode(encoded, sizeof(encoded), &out_metadata,
        &out_frame, 1u, &frame_count, NULL, 0u, &checkpoint_count) == HYR_INVALID);

    assert(hyr_replay_encode(&metadata, &frame, 1u, NULL, 0u,
        encoded, sizeof(encoded), &required) == HYR_OK);
    encoded[8] = 2u;
    assert(hyr_replay_decode(encoded, sizeof(encoded), &out_metadata,
        &out_frame, 1u, &frame_count, NULL, 0u, &checkpoint_count) == HYR_INVALID);

    {
        HyrReplayMetadata invalid = metadata;
        invalid.runtime_revision = 0u;
        assert(hyr_replay_encode(&invalid, &frame, 1u, NULL, 0u,
            encoded, sizeof(encoded), &required) == HYR_INVALID);
    }
}

static void test_input_and_checkpoint_ordering(void)
{
    const HyrReplayMetadata metadata = {60u, 1u, 2u, 3u, 4u, 5u, 5u, 6u};
    const HyrNetInputFrame unsorted_frames[] = {
        {7u, 1u, 0u, 0u, 0, 0},
        {6u, 2u, 1u, 0u, 0, 0}
    };
    const HyrNetInputFrame duplicate_player_tick[] = {
        {7u, 1u, 0u, 0u, 0, 0},
        {7u, 2u, 0u, 0u, 0, 0}
    };
    const HyrNetInputFrame duplicate_sequence[] = {
        {7u, 1u, 0u, 0u, 0, 0},
        {8u, 1u, 0u, 0u, 0, 0}
    };
    const HyrReplayCheckpoint unsorted_checkpoints[] = {{9u, 1u}, {8u, 2u}};
    uint8_t encoded[256];
    size_t required = 0u;

    assert(hyr_replay_encode(&metadata, unsorted_frames, 2u, NULL, 0u,
        encoded, sizeof(encoded), &required) == HYR_INVALID);
    assert(hyr_replay_encode(&metadata, duplicate_player_tick, 2u, NULL, 0u,
        encoded, sizeof(encoded), &required) == HYR_INVALID);
    assert(hyr_replay_encode(&metadata, duplicate_sequence, 2u, NULL, 0u,
        encoded, sizeof(encoded), &required) == HYR_INVALID);
    assert(hyr_replay_encode(&metadata, NULL, 0u, unsorted_checkpoints, 2u,
        encoded, sizeof(encoded), &required) == HYR_INVALID);
}

int main(void)
{
    test_round_trip_and_canonical_header();
    test_bounds_and_no_partial_output();
    test_corruption_version_and_bad_metadata();
    test_input_and_checkpoint_ordering();
    puts("HYR replay envelope tests: PASS");
    return 0;
}