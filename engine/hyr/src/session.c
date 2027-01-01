#include "hyr/hyr_session.h"

#include <string.h>

static size_t session_slot_index(const HyrSessionCoordinator *session, uint64_t tick) {
    return (size_t)(tick % (uint64_t)session->snapshot_capacity);
}

static int session_frame_values_equal(
    const HyrNetInputFrame *left, const HyrNetInputFrame *right) {
    return left->buttons == right->buttons &&
        left->axis_x == right->axis_x &&
        left->axis_y == right->axis_y;
}

static HyrSessionStatus session_map_status(HyrStatus status) {
    switch (status) {
    case HYR_OK: return HYR_SESSION_OK;
    case HYR_CAPACITY: return HYR_SESSION_CAPACITY;
    case HYR_STALE: return HYR_SESSION_STALE;
    case HYR_BUFFER_SMALL: return HYR_SESSION_CAPACITY;
    default: return HYR_SESSION_INVALID;
    }
}

static int session_timeline_has_slot(
    const HyrInputTimeline *timeline, uint64_t tick, uint32_t player_id) {
    size_t index;
    for (index = 0u; index < timeline->count; ++index) {
        const HyrNetInputFrame *frame = &timeline->frames[index];
        if (frame->tick == tick && frame->player_id == player_id) return 1;
    }
    return 0;
}

static HyrSessionStatus session_validate_frame_window(
    const HyrSessionCoordinator *session, HyrNetInputFrame frame) {
    const uint64_t current = session->simulated_tick;
    if (frame.tick < session->initial_tick) return HYR_SESSION_STALE;
    if (frame.tick < session->history_floor_tick) return HYR_SESSION_TOO_OLD;
    if (frame.tick < current &&
        current - frame.tick > (uint64_t)session->rollback_window_ticks) {
        return HYR_SESSION_TOO_OLD;
    }
    if (frame.tick > current &&
        frame.tick - current > (uint64_t)session->rollback_window_ticks) {
        return HYR_SESSION_STALE;
    }
    return HYR_SESSION_OK;
}

static void session_record_applied_input(
    HyrSessionCoordinator *session, HyrNetInputFrame frame) {
    HyrSessionAppliedSlot *slot =
        &session->applied[session_slot_index(session, frame.tick)];
    if (frame.tick >= session->simulated_tick ||
        slot->valid == 0u || slot->tick != frame.tick) return;

    HyrSessionInput *used = &slot->inputs[frame.player_id];
    if (!session_frame_values_equal(&used->frame, &frame)) {
        if (session->pending_rollback_tick == HYR_SESSION_INVALID_TICK ||
            frame.tick < session->pending_rollback_tick) {
            session->pending_rollback_tick = frame.tick;
        }
    } else {
        used->frame = frame;
        used->predicted = 0u;
    }
}

HyrSessionStatus hyr_session_init(
    HyrSessionCoordinator *session,
    const HyrSessionConfig *config,
    uint64_t world_id,
    HyrRollbackEntry *rollback_storage,
    size_t rollback_storage_count,
    HyrNetInputFrame *input_storage,
    size_t input_storage_count) {
    size_t snapshot_capacity;
    size_t required_custom_bytes;
    uint32_t player;
    HyrStatus status;

    if (session == NULL || config == NULL || world_id == 0u ||
        config->session_id == 0u ||
        config->player_count < 2u ||
        config->player_count > HYR_SESSION_MAX_PLAYERS ||
        config->local_player_id >= config->player_count ||
        config->rollback_window_ticks == 0u ||
        config->rollback_window_ticks > HYR_SESSION_MAX_ROLLBACK_TICKS ||
        config->max_prediction_ticks == 0u ||
        config->max_prediction_ticks > config->rollback_window_ticks ||
        rollback_storage == NULL || input_storage == NULL ||
        input_storage_count == 0u) {
        return HYR_SESSION_INVALID;
    }

    snapshot_capacity = (size_t)config->rollback_window_ticks + 1u;
    if (rollback_storage_count < snapshot_capacity) return HYR_SESSION_CAPACITY;

    if (config->custom_state_stride == 0u) {
        if (config->custom_state_storage != NULL ||
            config->custom_state_storage_bytes != 0u) return HYR_SESSION_INVALID;
    } else {
        if (config->custom_state_storage == NULL ||
            config->custom_state_stride > SIZE_MAX / snapshot_capacity) {
            return HYR_SESSION_INVALID;
        }
        required_custom_bytes = config->custom_state_stride * snapshot_capacity;
        if (config->custom_state_storage_bytes < required_custom_bytes) {
            return HYR_SESSION_CAPACITY;
        }
    }

    if (config->peer_ids[config->local_player_id] != 0u) return HYR_SESSION_INVALID;
    for (player = 0u; player < config->player_count; ++player) {
        uint32_t other;
        if (player == config->local_player_id) continue;
        if (config->peer_ids[player] == 0u) return HYR_SESSION_INVALID;
        for (other = player + 1u; other < config->player_count; ++other) {
            if (other != config->local_player_id &&
                config->peer_ids[player] == config->peer_ids[other]) {
                return HYR_SESSION_INVALID;
            }
        }
    }

    memset(session, 0, sizeof(*session));
    status = hyr_rollback_init(
        &session->rollback, rollback_storage, snapshot_capacity, world_id);
    if (status != HYR_OK) return session_map_status(status);
    status = hyr_input_timeline_init(
        &session->timeline, input_storage, input_storage_count);
    if (status != HYR_OK) return session_map_status(status);

    session->session_id = config->session_id;
    session->world_id = world_id;
    session->initial_tick = config->initial_tick;
    session->history_floor_tick = config->initial_tick;
    session->simulated_tick = config->initial_tick;
    session->pending_rollback_tick = HYR_SESSION_INVALID_TICK;
    session->player_count = config->player_count;
    session->local_player_id = config->local_player_id;
    session->rollback_window_ticks = config->rollback_window_ticks;
    session->max_prediction_ticks = config->max_prediction_ticks;
    session->snapshot_capacity = snapshot_capacity;
    session->custom_state_storage = config->custom_state_storage;
    session->custom_state_stride = config->custom_state_stride;
    memcpy(session->peer_ids, config->peer_ids, sizeof(session->peer_ids));
    session->initialized = 1u;
    return HYR_SESSION_OK;
}

HyrSessionStatus hyr_session_submit_local_input(
    HyrSessionCoordinator *session, HyrNetInputFrame frame) {
    HyrSessionStatus window_status;
    HyrStatus status;
    if (session == NULL || session->initialized != 1u ||
        frame.player_id != session->local_player_id || frame.sequence == 0u) {
        return HYR_SESSION_INVALID;
    }
    window_status = session_validate_frame_window(session, frame);
    if (window_status != HYR_SESSION_OK) return window_status;

    status = hyr_input_timeline_submit(&session->timeline, frame);
    if (status != HYR_OK) return session_map_status(status);
    session_record_applied_input(session, frame);
    return HYR_SESSION_OK;
}

HyrSessionStatus hyr_session_submit_authenticated_packet(
    HyrSessionCoordinator *session,
    uint64_t authenticated_peer_id,
    const uint8_t *packet,
    size_t packet_bytes) {
    HyrNetInputFrame frames[HYR_NET_PACKET_MAX_FRAMES];
    uint64_t pending_sequences[HYR_SESSION_MAX_PLAYERS];
    uint8_t touched_players[HYR_SESSION_MAX_PLAYERS] = {0u};
    HyrNetPacketInfo info;
    size_t frame_count = 0u;
    size_t new_entries = 0u;
    size_t index;
    uint32_t player;
    HyrStatus decode_status;

    if (session == NULL || session->initialized != 1u ||
        authenticated_peer_id == 0u || packet == NULL) return HYR_SESSION_INVALID;

    decode_status = hyr_net_input_packet_decode(
        packet, packet_bytes, session->session_id, frames,
        HYR_NET_PACKET_MAX_FRAMES, &frame_count, &info);
    if (decode_status != HYR_OK) return HYR_SESSION_INVALID;
    if (frame_count == 0u || info.packet_sequence == 0u) return HYR_SESSION_INVALID;

    memcpy(pending_sequences, session->timeline.latest_sequence, sizeof(pending_sequences));
    for (index = 0u; index < frame_count; ++index) {
        const HyrNetInputFrame frame = frames[index];
        HyrSessionStatus window_status;
        if (frame.player_id >= session->player_count ||
            frame.player_id == session->local_player_id ||
            session->peer_ids[frame.player_id] != authenticated_peer_id) {
            return HYR_SESSION_AUTH_REQUIRED;
        }
        if (info.packet_sequence <=
            session->latest_packet_sequence[frame.player_id]) return HYR_SESSION_STALE;
        if (frame.sequence <= pending_sequences[frame.player_id]) return HYR_SESSION_STALE;
        pending_sequences[frame.player_id] = frame.sequence;
        touched_players[frame.player_id] = 1u;

        window_status = session_validate_frame_window(session, frame);
        if (window_status != HYR_SESSION_OK) return window_status;

        if (!session_timeline_has_slot(&session->timeline, frame.tick, frame.player_id)) {
            ++new_entries;
        }
    }

    if (new_entries > session->timeline.capacity - session->timeline.count) {
        return HYR_SESSION_CAPACITY;
    }

    /* Full batch validation precedes mutation, so malformed packets never
       publish a prefix of their input frames into the live timeline. */
    for (index = 0u; index < frame_count; ++index) {
        HyrStatus submit_status = hyr_input_timeline_submit(&session->timeline, frames[index]);
        if (submit_status != HYR_OK) return session_map_status(submit_status);
    }
    for (player = 0u; player < session->player_count; ++player) {
        if (touched_players[player] != 0u) {
            session->latest_packet_sequence[player] = info.packet_sequence;
        }
    }
    for (index = 0u; index < frame_count; ++index) {
        session_record_applied_input(session, frames[index]);
    }
    return HYR_SESSION_OK;
}


static int session_frame_before(const HyrNetInputFrame *left, const HyrNetInputFrame *right) {
    return left->tick < right->tick ||
        (left->tick == right->tick && left->player_id < right->player_id);
}

HyrSessionStatus hyr_session_prune_before(HyrSessionCoordinator *session, uint64_t tick) {
    HyrNetInputFrame baseline[HYR_SESSION_MAX_PLAYERS];
    uint8_t has_baseline[HYR_SESSION_MAX_PLAYERS] = {0u};
    size_t read_index;
    size_t write_index = 0u;
    size_t index;
    size_t previous_next_write;
    uint32_t player;

    if (session == NULL || session->initialized != 1u ||
        tick < session->history_floor_tick || tick > session->simulated_tick ||
        (session->pending_rollback_tick != HYR_SESSION_INVALID_TICK &&
         session->pending_rollback_tick < tick)) {
        return HYR_SESSION_INVALID;
    }
    if (tick == session->history_floor_tick) return HYR_SESSION_OK;

    /* Keep the newest pre-floor input per player as the prediction baseline
       needed if the oldest retained tick later has to be replayed. */
    for (read_index = 0u; read_index < session->timeline.count; ++read_index) {
        const HyrNetInputFrame frame = session->timeline.frames[read_index];
        player = frame.player_id;
        if (player >= session->player_count || frame.tick >= tick) continue;
        if (has_baseline[player] == 0u || frame.tick > baseline[player].tick) {
            baseline[player] = frame;
            has_baseline[player] = 1u;
        }
    }

    /* Compact retained frames first, then insert at most one baseline per player. */
    for (read_index = 0u; read_index < session->timeline.count; ++read_index) {
        const HyrNetInputFrame frame = session->timeline.frames[read_index];
        if (frame.tick >= tick) {
            session->timeline.frames[write_index] = frame;
            ++write_index;
        }
    }
    session->timeline.count = write_index;

    for (player = 0u; player < session->player_count; ++player) {
        size_t insert_at;
        if (has_baseline[player] == 0u) continue;
        insert_at = session->timeline.count;
        while (insert_at > 0u &&
            session_frame_before(&baseline[player],
                &session->timeline.frames[insert_at - 1u])) {
            session->timeline.frames[insert_at] =
                session->timeline.frames[insert_at - 1u];
            --insert_at;
        }
        session->timeline.frames[insert_at] = baseline[player];
        ++session->timeline.count;
    }

    /* Old frames cannot be corrected after the floor moves forward. */
    previous_next_write = session->rollback.next_write;
    session->rollback.count = 0u;
    session->rollback.next_write = session->rollback.capacity;
    for (index = 0u; index < session->rollback.capacity; ++index) {
        HyrRollbackEntry *entry = &session->rollback.entries[index];
        if (entry->valid == 1u && entry->tick < tick) entry->valid = 0u;
        if (entry->valid == 1u) {
            ++session->rollback.count;
        } else if (session->rollback.next_write == session->rollback.capacity) {
            session->rollback.next_write = index;
        }
    }
    if (session->rollback.next_write == session->rollback.capacity) {
        session->rollback.next_write = previous_next_write % session->rollback.capacity;
    }

    for (index = 0u; index < HYR_SESSION_MAX_ROLLBACK_TICKS + 1u; ++index) {
        if (session->applied[index].valid == 1u &&
            session->applied[index].tick < tick) {
            session->applied[index].valid = 0u;
        }
        if (session->snapshots[index].valid == 1u &&
            session->snapshots[index].tick < tick) {
            session->snapshots[index].valid = 0u;
        }
    }
    session->history_floor_tick = tick;
    return HYR_SESSION_OK;
}

static HyrSessionStatus session_capture_custom_state(
    HyrSessionCoordinator *session,
    uint64_t tick,
    void *game_state,
    const HyrSessionStateOps *state_ops) {
    size_t index;
    size_t written = 0u;
    HyrSessionStatus status;
    HyrSessionSnapshotSlot *slot;

    if (session->custom_state_stride == 0u) {
        return state_ops == NULL ? HYR_SESSION_OK : HYR_SESSION_INVALID;
    }
    if (state_ops == NULL || state_ops->capture == NULL || state_ops->restore == NULL) {
        return HYR_SESSION_INVALID;
    }

    index = session_slot_index(session, tick);
    status = state_ops->capture(
        game_state, tick,
        session->custom_state_storage + index * session->custom_state_stride,
        session->custom_state_stride, &written);
    if (status != HYR_SESSION_OK || written > session->custom_state_stride) {
        return HYR_SESSION_SNAPSHOT_FAILED;
    }
    slot = &session->snapshots[index];
    slot->tick = tick;
    slot->bytes = written;
    slot->valid = 1u;
    return HYR_SESSION_OK;
}

static HyrSessionStatus session_restore_custom_state(
    const HyrSessionCoordinator *session,
    uint64_t tick,
    void *game_state,
    const HyrSessionStateOps *state_ops) {
    size_t index;
    const HyrSessionSnapshotSlot *slot;
    if (session->custom_state_stride == 0u) return HYR_SESSION_OK;
    if (state_ops == NULL || state_ops->restore == NULL) return HYR_SESSION_INVALID;

    index = session_slot_index(session, tick);
    slot = &session->snapshots[index];
    if (slot->valid != 1u || slot->tick != tick || slot->bytes > session->custom_state_stride) {
        return HYR_SESSION_TOO_OLD;
    }
    if (state_ops->restore(
            game_state, tick,
            session->custom_state_storage + index * session->custom_state_stride,
            slot->bytes) != HYR_SESSION_OK) {
        return HYR_SESSION_SNAPSHOT_FAILED;
    }
    return HYR_SESSION_OK;
}

static void session_rebuild_confirmed_before(
    HyrSessionCoordinator *session, uint64_t tick) {
    size_t index;
    uint32_t player;
    memset(session->has_last_confirmed, 0, sizeof(session->has_last_confirmed));
    memset(session->last_confirmed, 0, sizeof(session->last_confirmed));
    memset(session->last_confirmed_tick, 0, sizeof(session->last_confirmed_tick));

    for (index = 0u; index < session->timeline.count; ++index) {
        const HyrNetInputFrame *frame = &session->timeline.frames[index];
        player = frame->player_id;
        if (player < session->player_count && frame->tick < tick &&
            (session->has_last_confirmed[player] == 0u ||
             frame->tick > session->last_confirmed_tick[player])) {
            session->last_confirmed[player] = *frame;
            session->last_confirmed_tick[player] = frame->tick;
            session->has_last_confirmed[player] = 1u;
        }
    }
}

static HyrSessionStatus session_simulate_one(
    HyrSessionCoordinator *session,
    HyrWorld *world,
    void *game_state,
    const HyrSessionStateOps *state_ops,
    HyrSessionStepFn step,
    int is_rollback,
    HyrSessionReport *report) {
    HyrSessionInput inputs[HYR_SESSION_MAX_PLAYERS];
    HyrNetInputFrame next_confirmed[HYR_SESSION_MAX_PLAYERS];
    uint64_t next_confirmed_tick[HYR_SESSION_MAX_PLAYERS];
    uint8_t next_has_confirmed[HYR_SESSION_MAX_PLAYERS];
    HyrWorld world_backup;
    HyrSessionAppliedSlot *applied;
    uint64_t tick = world->tick;
    uint32_t player;
    uint32_t predicted_count = 0u;
    HyrStatus callback_status;

    if (tick == UINT64_MAX) return HYR_SESSION_STALE;
    memcpy(next_confirmed, session->last_confirmed, sizeof(next_confirmed));
    memcpy(next_confirmed_tick, session->last_confirmed_tick, sizeof(next_confirmed_tick));
    memcpy(next_has_confirmed, session->has_last_confirmed, sizeof(next_has_confirmed));

    memset(inputs, 0, sizeof(inputs));
    for (player = 0u; player < session->player_count; ++player) {
        HyrNetInputFrame confirmed;
        if (hyr_input_timeline_get(&session->timeline, tick, player, &confirmed) == HYR_OK) {
            inputs[player].frame = confirmed;
            inputs[player].predicted = 0u;
            next_confirmed[player] = confirmed;
            next_confirmed_tick[player] = tick;
            next_has_confirmed[player] = 1u;
            continue;
        }

        if (player == session->local_player_id) return HYR_SESSION_NEED_INPUT;

        {
            uint64_t prediction_age = next_has_confirmed[player] != 0u
                ? tick - next_confirmed_tick[player]
                : tick - session->initial_tick + 1u;
            if (prediction_age > (uint64_t)session->max_prediction_ticks) {
                return HYR_SESSION_PREDICTION_LIMIT;
            }
        }
        if (next_has_confirmed[player] != 0u) {
            inputs[player].frame = next_confirmed[player];
        }
        inputs[player].frame.tick = tick;
        inputs[player].frame.sequence = 0u;
        inputs[player].frame.player_id = player;
        inputs[player].predicted = 1u;
        ++predicted_count;
    }

    world_backup = *world;
    if (hyr_rollback_capture(&session->rollback, world) != HYR_OK) {
        return HYR_SESSION_SNAPSHOT_FAILED;
    }
    {
        HyrSessionStatus snapshot_status =
            session_capture_custom_state(session, tick, game_state, state_ops);
        if (snapshot_status != HYR_SESSION_OK) return snapshot_status;
    }

    callback_status = step(game_state, world, tick, inputs, session->player_count);
    if (callback_status != HYR_OK || world->world_id != session->world_id ||
        world->tick != tick + 1u) {
        *world = world_backup;
        (void)session_restore_custom_state(session, tick, game_state, state_ops);
        if (report != NULL) report->callback_status = callback_status;
        return HYR_SESSION_SIMULATION_FAILED;
    }

    applied = &session->applied[session_slot_index(session, tick)];
    applied->tick = tick;
    applied->valid = 1u;
    memcpy(applied->inputs, inputs, sizeof(inputs));
    memcpy(session->last_confirmed, next_confirmed, sizeof(next_confirmed));
    memcpy(session->last_confirmed_tick, next_confirmed_tick, sizeof(next_confirmed_tick));
    memcpy(session->has_last_confirmed, next_has_confirmed, sizeof(next_has_confirmed));
    session->simulated_tick = world->tick;

    if (report != NULL) {
        if (is_rollback != 0) {
            ++report->rollback_steps;
        } else {
            ++report->simulated_steps;
        }
        report->predicted_frames += predicted_count;
    }
    return HYR_SESSION_OK;
}

static HyrSessionStatus session_process_rollback(
    HyrSessionCoordinator *session,
    HyrWorld *world,
    void *game_state,
    const HyrSessionStateOps *state_ops,
    HyrSessionStepFn step,
    HyrSessionReport *report) {
    const uint64_t target_tick = session->pending_rollback_tick;
    const uint64_t head_tick = world->tick;
    HyrWorld head_backup;
    HyrSessionStatus status;

    if (target_tick == HYR_SESSION_INVALID_TICK) return HYR_SESSION_OK;
    if (target_tick >= head_tick) {
        session->pending_rollback_tick = HYR_SESSION_INVALID_TICK;
        return HYR_SESSION_OK;
    }
    if (target_tick < session->initial_tick ||
        head_tick - target_tick > (uint64_t)session->rollback_window_ticks) {
        return HYR_SESSION_TOO_OLD;
    }

    head_backup = *world;
    status = session_capture_custom_state(session, head_tick, game_state, state_ops);
    if (status != HYR_SESSION_OK) return status;

    if (hyr_rollback_restore(&session->rollback, world, target_tick) != HYR_OK) {
        return HYR_SESSION_TOO_OLD;
    }
    status = session_restore_custom_state(session, target_tick, game_state, state_ops);
    if (status != HYR_SESSION_OK) {
        *world = head_backup;
        (void)session_restore_custom_state(session, head_tick, game_state, state_ops);
        return status;
    }
    if (hyr_rollback_discard_after(&session->rollback, target_tick) != HYR_OK) {
        *world = head_backup;
        (void)session_restore_custom_state(session, head_tick, game_state, state_ops);
        return HYR_SESSION_SNAPSHOT_FAILED;
    }

    session_rebuild_confirmed_before(session, target_tick);
    session->simulated_tick = target_tick;
    session->pending_rollback_tick = HYR_SESSION_INVALID_TICK;

    while (world->tick < head_tick) {
        status = session_simulate_one(
            session, world, game_state, state_ops, step, 1, report);
        if (status != HYR_SESSION_OK) {
            *world = head_backup;
            session->simulated_tick = head_tick;
            (void)session_restore_custom_state(session, head_tick, game_state, state_ops);
            (void)hyr_rollback_discard_after(&session->rollback, target_tick);
            (void)hyr_rollback_capture(&session->rollback, world);
            session_rebuild_confirmed_before(session, head_tick);
            session->pending_rollback_tick = target_tick;
            return status;
        }
    }
    return HYR_SESSION_OK;
}

HyrSessionStatus hyr_session_advance(
    HyrSessionCoordinator *session,
    HyrWorld *world,
    void *game_state,
    const HyrSessionStateOps *state_ops,
    HyrSessionStepFn step,
    uint32_t max_new_ticks,
    HyrSessionReport *out_report) {
    HyrSessionReport report;
    HyrSessionStatus status;
    uint32_t step_index;

    memset(&report, 0, sizeof(report));
    if (session == NULL || session->initialized != 1u || world == NULL ||
        step == NULL || out_report == NULL || world->world_id != session->world_id ||
        world->tick != session->simulated_tick) {
        return HYR_SESSION_INVALID;
    }
    if ((session->custom_state_stride == 0u && state_ops != NULL) ||
        (session->custom_state_stride != 0u &&
         (state_ops == NULL || state_ops->capture == NULL || state_ops->restore == NULL))) {
        return HYR_SESSION_INVALID;
    }

    status = session_process_rollback(session, world, game_state, state_ops, step, &report);
    if (status != HYR_SESSION_OK) {
        report.tick = world->tick;
        *out_report = report;
        return status;
    }

    for (step_index = 0u; step_index < max_new_ticks; ++step_index) {
        status = session_simulate_one(
            session, world, game_state, state_ops, step, 0, &report);
        if (status != HYR_SESSION_OK) break;
    }

    report.tick = world->tick;
    *out_report = report;
    return status == HYR_SESSION_OK ? HYR_SESSION_OK : status;
}

HyrSessionStatus hyr_session_verify_state_hash(
    const HyrSessionCoordinator *session,
    const HyrWorld *world,
    uint64_t tick,
    uint64_t remote_hash) {
    uint64_t local_hash;
    if (session == NULL || session->initialized != 1u || world == NULL ||
        world->world_id != session->world_id) return HYR_SESSION_INVALID;
    if (tick != world->tick || tick != session->simulated_tick) return HYR_SESSION_STALE;
    if (hyr_world_state_hash(world, &local_hash) != HYR_OK) return HYR_SESSION_INVALID;
    return local_hash == remote_hash ? HYR_SESSION_OK : HYR_SESSION_DESYNC;
}
