# HYR session coordinator v1

## Purpose

The session coordinator composes the existing HYR snapshot ring, ordered input timeline and versioned input packet codec into a bounded, host-driven rollback loop. It is an in-process runtime component. It does not create sockets, authenticate credentials, discover peers or run a matchmaking service.

Public API: `hyr/hyr_session.h`.

## Integration sequence

1. Create one authoritative `HyrWorld` and initialize it at `config.initial_tick`.
2. Allocate a rollback ring with at least `rollback_window_ticks + 1` entries and an input timeline with enough capacity for queued frames.
3. Configure one local player. Every remote player maps to one unique nonzero peer ID. The local player slot has peer ID zero.
4. Optionally provide fixed-stride caller-owned custom snapshots and capture/restore callbacks for authoritative game state outside `HyrWorld`.
5. Submit one local frame for every tick that the simulation is allowed to execute.
6. The host authenticates incoming transport traffic, maps the authenticated peer to its configured peer ID, then calls `hyr_session_submit_authenticated_packet`.
7. Call `hyr_session_advance` from the session's serialized owner thread. The game callback receives one ordered input per player and must advance the world by exactly one fixed tick.

## Prediction and rollback

For an absent remote frame, the coordinator repeats the most recent confirmed frame for that player. Before the first confirmed frame it predicts neutral input. Prediction age is bounded by `max_prediction_ticks`; once exceeded, the coordinator returns `HYR_SESSION_PREDICTION_LIMIT` without simulating that tick.

A late frame that differs from input previously applied to a simulated tick marks the earliest correction. On the next advance, HYR restores that tick's world snapshot and custom game-state snapshot, discards later world snapshots, rebuilds the confirmed-input cache and resimulates to the old head. Identical late frames simply replace the predicted marker with a confirmed record and do not trigger unnecessary replay.

## History maintenance

Call `hyr_session_prune_before` as the oldest correctable tick advances. HYR keeps one latest confirmed pre-floor input per player as a prediction baseline, retains all frames at/after the floor, and releases older world/custom snapshots and applied-input slots. The floor is monotonic; late frames older than it are rejected. Choose the floor consistently with network latency and the rollback budget.

## Packet and trust boundary

The existing HYR packet codec remains the wire envelope. The caller supplies `authenticated_peer_id` only after the transport has authenticated the sender. HYR checks that every frame in the packet belongs to that peer, checks monotonic packet/frame sequences, validates the entire decoded batch and available timeline capacity before publishing any frame.

CRC32 detects accidental corruption only. Do not treat it as authentication, anti-cheat protection or a cryptographic signature. Transport encryption, credentials, connection lifecycle, congestion control, NAT traversal, matchmaking and service telemetry remain host/service work.

## Custom state and determinism

HYR snapshots its own `HyrWorld`. Authoritative state external to that struct must be captured/restored by `HyrSessionStateOps` using the configured fixed stride. This includes game-owned simulation state and external plugin worlds that are expected to roll back. Every capture must report no more bytes than the configured stride. Callbacks must be deterministic, bounded and serialized with the coordinator.

A game callback returns `HYR_OK` only after advancing `world.tick` by exactly one. On callback failure or invalid tick advancement, HYR restores the pre-step world and custom state. The coordinator does not promise bit-identical results for nondeterministic third-party physics or floating-point providers.

## Limits and failure behavior

- 2–8 players, up to 255 rollback ticks, with an explicitly configured prediction horizon.
- Caller-owned world snapshot ring, input frame storage and optional fixed-stride custom snapshot storage.
- Frames outside the rollback window are rejected as too old/stale.
- Unknown peer ownership, duplicate/stale sequences, malformed packets and full input storage fail before batch publication.
- Snapshot failure, callback failure and desync have distinct status results.
- No built-in scheduler, worker pool, transport, reliable delivery or persistence.

## Verification

`test_hyr_session` exercises neutral/last-input prediction, peer ownership rejection, late-input correction, custom-state restoration, replay to the former head, state-hash matching/mismatch and prediction-horizon enforcement.

Build and run the core tests:

```sh
cmake -S engine/hyr -B build/hyr -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Run the optional Jolt CCD regression:

```sh
cmake -S engine/hyr -B build/hyr-jolt -DBUILD_TESTING=ON -DHYR_ENABLE_JOLT_PHYSICS=ON
cmake --build build/hyr-jolt --parallel
ctest --test-dir build/hyr-jolt --output-on-failure
```

The Jolt regression sends a dynamic sphere through a thin wall at high speed in one fixed step and checks that LinearCast prevents tunnelling. Passing on one target is a regression result, not complete physics qualification.
