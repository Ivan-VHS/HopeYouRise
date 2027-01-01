#include "hyr/hyr_session.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct GameState {
    uint64_t score;
} GameState;

static HyrSessionStatus capture_game_state(
    void *game_state, uint64_t tick, uint8_t *output,
    size_t output_capacity, size_t *written_bytes) {
    GameState *state = (GameState *)game_state;
    (void)tick;
    if (state == NULL || output == NULL || written_bytes == NULL ||
        output_capacity < sizeof(state->score)) return HYR_SESSION_INVALID;
    memcpy(output, &state->score, sizeof(state->score));
    *written_bytes = sizeof(state->score);
    return HYR_SESSION_OK;
}

static HyrSessionStatus restore_game_state(
    void *game_state, uint64_t tick, const uint8_t *snapshot, size_t snapshot_bytes) {
    GameState *state = (GameState *)game_state;
    (void)tick;
    if (state == NULL || snapshot == NULL || snapshot_bytes != sizeof(state->score)) {
        return HYR_SESSION_INVALID;
    }
    memcpy(&state->score, snapshot, sizeof(state->score));
    return HYR_SESSION_OK;
}

static HyrStatus simulate_game_tick(
    void *game_state, HyrWorld *world, uint64_t tick,
    const HyrSessionInput *inputs, uint32_t player_count) {
    GameState *state = (GameState *)game_state;
    HyrReport advance_report;
    uint32_t player;
    uint64_t delta = 0u;
    (void)tick;
    for (player = 0u; player < player_count; ++player) {
        delta += inputs[player].frame.buttons;
    }
    state->score += delta;
    if (hyr_advance(world, UINT64_C(16666667), 1u, &advance_report) != HYR_OK ||
        advance_report.steps != 1u) return HYR_INVALID;
    return HYR_OK;
}

int main(void) {
    HyrWorld world;
    HyrSessionCoordinator session;
    HyrRollbackEntry rollback_storage[9];
    HyrNetInputFrame input_storage[64];
    uint8_t custom_snapshots[9u * sizeof(uint64_t)];
    HyrSessionConfig config;
    HyrSessionStateOps state_ops;
    HyrSessionReport report;
    HyrNetInputFrame local_input;
    HyrNetInputFrame remote_input;
    uint8_t packet[HYR_NET_PACKET_MAX_BYTES];
    size_t packet_bytes = 0u;
    uint64_t world_hash = 0u;
    GameState game_state = {0u};

    memset(&config, 0, sizeof(config));
    assert(hyr_world_init(&world, 77u, 60u) == HYR_OK);

    config.session_id = UINT64_C(0x4859525345535331);
    config.initial_tick = 0u;
    config.player_count = 2u;
    config.local_player_id = 0u;
    config.rollback_window_ticks = 8u;
    config.max_prediction_ticks = 2u;
    config.peer_ids[1] = UINT64_C(0xCAFE);
    config.custom_state_storage = custom_snapshots;
    config.custom_state_stride = sizeof(uint64_t);
    config.custom_state_storage_bytes = sizeof(custom_snapshots);

    assert(hyr_session_init(
        &session, &config, world.world_id,
        rollback_storage, 9u, input_storage, 64u) == HYR_SESSION_OK);

    state_ops.capture = capture_game_state;
    state_ops.restore = restore_game_state;

    memset(&local_input, 0, sizeof(local_input));
    local_input.tick = 0u;
    local_input.sequence = 1u;
    local_input.player_id = 0u;
    local_input.buttons = 1u;
    assert(hyr_session_submit_local_input(&session, local_input) == HYR_SESSION_OK);

    /* The remote player is initially predicted as neutral. */
    assert(hyr_session_advance(
        &session, &world, &game_state, &state_ops,
        simulate_game_tick, 1u, &report) == HYR_SESSION_OK);
    assert(report.tick == 1u);
    assert(report.simulated_steps == 1u);
    assert(report.predicted_frames == 1u);
    assert(game_state.score == 1u);

    memset(&remote_input, 0, sizeof(remote_input));
    remote_input.tick = 0u;
    remote_input.sequence = 1u;
    remote_input.player_id = 1u;
    remote_input.buttons = 2u;
    assert(hyr_net_input_packet_encode(
        config.session_id, 1u, &remote_input, 1u,
        packet, sizeof(packet), &packet_bytes) == HYR_OK);

    /* A transport identity mismatch is rejected before timeline mutation. */
    assert(hyr_session_submit_authenticated_packet(
        &session, UINT64_C(0xDEAD), packet, packet_bytes) ==
        HYR_SESSION_AUTH_REQUIRED);
    assert(session.timeline.count == 1u);

    assert(hyr_session_submit_authenticated_packet(
        &session, UINT64_C(0xCAFE), packet, packet_bytes) == HYR_SESSION_OK);

    /* The late remote frame differs from prediction: restore tick 0 and replay. */
    assert(hyr_session_advance(
        &session, &world, &game_state, &state_ops,
        simulate_game_tick, 0u, &report) == HYR_SESSION_OK);
    assert(report.tick == 1u);
    assert(report.rollback_steps == 1u);
    assert(report.simulated_steps == 0u);
    assert(game_state.score == 3u);

    assert(hyr_world_state_hash(&world, &world_hash) == HYR_OK);
    assert(hyr_session_verify_state_hash(
        &session, &world, world.tick, world_hash) == HYR_SESSION_OK);
    assert(hyr_session_verify_state_hash(
        &session, &world, world.tick, world_hash ^ UINT64_C(1)) ==
        HYR_SESSION_DESYNC);

    /* Prediction has a hard horizon; local input may not outrun remote certainty. */
    local_input.tick = 1u;
    local_input.sequence = 2u;
    assert(hyr_session_submit_local_input(&session, local_input) == HYR_SESSION_OK);
    local_input.tick = 2u;
    local_input.sequence = 3u;
    assert(hyr_session_submit_local_input(&session, local_input) == HYR_SESSION_OK);
    local_input.tick = 3u;
    local_input.sequence = 4u;
    assert(hyr_session_submit_local_input(&session, local_input) == HYR_SESSION_OK);

    assert(hyr_session_advance(
        &session, &world, &game_state, &state_ops,
        simulate_game_tick, 4u, &report) == HYR_SESSION_PREDICTION_LIMIT);
    assert(report.tick == 3u);
    assert(report.simulated_steps == 2u);
    assert(game_state.score == 9u);

    assert(hyr_session_prune_before(&session, 2u) == HYR_SESSION_OK);
    assert(session.history_floor_tick == 2u);
    assert(session.timeline.count == 4u);

    /* A correction to a predicted frame blocks pruning past its snapshot. */
    remote_input.tick = 2u;
    remote_input.sequence = 2u;
    remote_input.buttons = 4u;
    assert(hyr_net_input_packet_encode(
        config.session_id, 2u, &remote_input, 1u,
        packet, sizeof(packet), &packet_bytes) == HYR_OK);
    assert(hyr_session_submit_authenticated_packet(
        &session, UINT64_C(0xCAFE), packet, packet_bytes) == HYR_SESSION_OK);
    assert(session.pending_rollback_tick == 2u);
    assert(hyr_session_prune_before(&session, 3u) == HYR_SESSION_INVALID);

    assert(hyr_session_advance(
        &session, &world, &game_state, &state_ops,
        simulate_game_tick, 0u, &report) == HYR_SESSION_OK);
    assert(report.rollback_steps == 1u);
    assert(report.tick == 3u);
    assert(game_state.score == 11u);

    assert(hyr_session_prune_before(&session, 3u) == HYR_SESSION_OK);
    assert(session.history_floor_tick == 3u);
    assert(session.timeline.count == 3u);
    {
        HyrNetInputFrame too_old = local_input;
        too_old.tick = 2u;
        too_old.sequence = 5u;
        assert(hyr_session_submit_local_input(&session, too_old) == HYR_SESSION_TOO_OLD);
    }

    puts("HYR session coordinator tests: PASS");
    return 0;
}
