#ifndef HYR_SESSION_H
#define HYR_SESSION_H

#include "hyr/hyr_rollback.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_SESSION_MAX_PLAYERS HYR_ROLLBACK_MAX_PLAYERS
#define HYR_SESSION_MAX_ROLLBACK_TICKS 255u
#define HYR_SESSION_INVALID_TICK UINT64_MAX

typedef enum HyrSessionStatus {
    HYR_SESSION_OK = 0,
    HYR_SESSION_INVALID,
    HYR_SESSION_CAPACITY,
    HYR_SESSION_STALE,
    HYR_SESSION_AUTH_REQUIRED,
    HYR_SESSION_NEED_INPUT,
    HYR_SESSION_PREDICTION_LIMIT,
    HYR_SESSION_TOO_OLD,
    HYR_SESSION_SNAPSHOT_FAILED,
    HYR_SESSION_SIMULATION_FAILED,
    HYR_SESSION_DESYNC
} HyrSessionStatus;

typedef struct HyrSessionConfig {
    uint64_t session_id;
    uint64_t initial_tick;
    uint64_t peer_ids[HYR_SESSION_MAX_PLAYERS];
    uint32_t player_count;
    uint32_t local_player_id;
    uint32_t rollback_window_ticks;
    uint32_t max_prediction_ticks;
    /* Optional fixed-stride snapshots for game-owned state outside HyrWorld. */
    uint8_t *custom_state_storage;
    size_t custom_state_stride;
    size_t custom_state_storage_bytes;
} HyrSessionConfig;

typedef struct HyrSessionInput {
    HyrNetInputFrame frame;
    uint8_t predicted;
    uint8_t reserved[7];
} HyrSessionInput;

typedef struct HyrSessionAppliedSlot {
    uint64_t tick;
    uint8_t valid;
    uint8_t reserved[7];
    HyrSessionInput inputs[HYR_SESSION_MAX_PLAYERS];
} HyrSessionAppliedSlot;

typedef struct HyrSessionSnapshotSlot {
    uint64_t tick;
    size_t bytes;
    uint8_t valid;
    uint8_t reserved[7];
} HyrSessionSnapshotSlot;

typedef struct HyrSessionCoordinator {
    HyrRollbackBuffer rollback;
    HyrInputTimeline timeline;
    HyrSessionAppliedSlot applied[HYR_SESSION_MAX_ROLLBACK_TICKS + 1u];
    HyrSessionSnapshotSlot snapshots[HYR_SESSION_MAX_ROLLBACK_TICKS + 1u];
    HyrNetInputFrame last_confirmed[HYR_SESSION_MAX_PLAYERS];
    uint64_t last_confirmed_tick[HYR_SESSION_MAX_PLAYERS];
    uint64_t peer_ids[HYR_SESSION_MAX_PLAYERS];
    uint64_t latest_packet_sequence[HYR_SESSION_MAX_PLAYERS];
    uint8_t has_last_confirmed[HYR_SESSION_MAX_PLAYERS];
    uint8_t reserved[HYR_SESSION_MAX_PLAYERS];
    uint8_t *custom_state_storage;
    size_t custom_state_stride;
    size_t snapshot_capacity;
    uint64_t session_id;
    uint64_t world_id;
    uint64_t initial_tick;
    uint64_t history_floor_tick;
    uint64_t simulated_tick;
    uint64_t pending_rollback_tick;
    uint32_t player_count;
    uint32_t local_player_id;
    uint32_t rollback_window_ticks;
    uint32_t max_prediction_ticks;
    uint8_t initialized;
    uint8_t reserved_state[7];
} HyrSessionCoordinator;

typedef HyrSessionStatus (*HyrSessionCaptureStateFn)(
    void *game_state, uint64_t tick, uint8_t *output,
    size_t output_capacity, size_t *written_bytes);

typedef HyrSessionStatus (*HyrSessionRestoreStateFn)(
    void *game_state, uint64_t tick, const uint8_t *snapshot, size_t snapshot_bytes);

typedef struct HyrSessionStateOps {
    HyrSessionCaptureStateFn capture;
    HyrSessionRestoreStateFn restore;
} HyrSessionStateOps;

typedef HyrStatus (*HyrSessionStepFn)(
    void *game_state, HyrWorld *world, uint64_t tick,
    const HyrSessionInput *inputs, uint32_t player_count);

typedef struct HyrSessionReport {
    uint64_t tick;
    uint32_t simulated_steps;
    uint32_t rollback_steps;
    uint32_t predicted_frames;
    HyrStatus callback_status;
} HyrSessionReport;

/*
 * A deterministic rollback coordinator around HYR's existing world snapshots,
 * input timeline and packet codec.
 *
 * The host must authenticate the transport peer before calling
 * hyr_session_submit_authenticated_packet. Packet CRC32 is not authentication.
 * The game supplies deterministic step and optional custom-state snapshot
 * callbacks; all callbacks and coordinator mutations are serialized by the host.
 */
HyrSessionStatus hyr_session_init(
    HyrSessionCoordinator *session,
    const HyrSessionConfig *config,
    uint64_t world_id,
    HyrRollbackEntry *rollback_storage,
    size_t rollback_storage_count,
    HyrNetInputFrame *input_storage,
    size_t input_storage_count);

HyrSessionStatus hyr_session_submit_local_input(
    HyrSessionCoordinator *session, HyrNetInputFrame frame);

HyrSessionStatus hyr_session_submit_authenticated_packet(
    HyrSessionCoordinator *session,
    uint64_t authenticated_peer_id,
    const uint8_t *packet,
    size_t packet_bytes);

/* Retain one confirmed baseline frame per player and all frames at/after tick. */
HyrSessionStatus hyr_session_prune_before(HyrSessionCoordinator *session, uint64_t tick);

HyrSessionStatus hyr_session_advance(
    HyrSessionCoordinator *session,
    HyrWorld *world,
    void *game_state,
    const HyrSessionStateOps *state_ops,
    HyrSessionStepFn step,
    uint32_t max_new_ticks,
    HyrSessionReport *out_report);

/* Hash comparison is valid only for the live world tick. The digest is not an
 * authentication primitive; a mismatch is a deterministic desync signal. */
HyrSessionStatus hyr_session_verify_state_hash(
    const HyrSessionCoordinator *session,
    const HyrWorld *world,
    uint64_t tick,
    uint64_t remote_hash);

#ifdef __cplusplus
}
#endif
#endif
