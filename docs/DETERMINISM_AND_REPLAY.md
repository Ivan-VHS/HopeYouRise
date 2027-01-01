# Determinism, replay and rollback

## Authoritative time

- The host supplies monotonic elapsed time.
- HYR converts elapsed time into a bounded number of fixed simulation ticks.
- The simulation tick rate is part of the runtime/game profile and therefore part of replay identity.
- Render interpolation and UI/presentation time never advance authoritative game state.
- Catch-up work is bounded; overflow, stale state and invalid tick transitions fail closed.

## Numeric and identity rules

- Q16.16 integer values are used by the core fixed-point path.
- Entity handles are qualified by world identity, slot and generation.
- Retired or stale generations must not resolve to new entities.
- World hashes serialize logical fields in canonical order, not struct padding or native pointer values.
- The current state digest is a non-cryptographic divergence detector. It is not a signature, MAC, anti-cheat mechanism or remote trust proof.

## Input timeline

Input is normalized by the host and submitted with a target tick, stable sequence and device generation. The receiver validates capacity, sequence continuity, tick ordering and device identity before making the batch visible to simulation.

A focus loss or device-generation change must clear held input state rather than leave phantom presses. The game owns action mapping and command semantics; the host owns physical input acquisition.

## Snapshot and rollback primitives

HYR contains a caller-owned snapshot ring and an ordered per-player input timeline. These primitives support local replay/debugging and future rollback coordination. They do not by themselves:

- authenticate a peer or establish a secure session;
- transport packets, discover endpoints or traverse NAT;
- predict missing remote inputs;
- decide game-specific command replay after restoration;
- prove that a public online service is operational.

## Replay envelope requirements

A persistent replay format should identify the game/runtime/policy revisions, tick rate, seed, initial-state digest, normalized tick-indexed inputs, expected checkpoints and compatibility status. Replay files need explicit magic/version/width/bounds and a safe migration policy. A changed simulation rule must not silently reinterpret an older replay.

## Required tests

- identical initial state plus identical ordered inputs yields identical checkpoint/final digests;
- malformed, duplicate or decreasing input sequence is rejected;
- stale entity generations do not resolve;
- overflow and over-budget catch-up do not partially mutate the live world;
- snapshot restore returns the exact stored tick state;
- replay divergence reports the first checkpoint that differs;
- host/network authentication is tested separately from the non-cryptographic state hash.
