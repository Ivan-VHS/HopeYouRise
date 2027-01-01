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

HYR contains a caller-owned snapshot ring and an ordered per-player input timeline. These primitives support local replay/debugging and future rollback coordination. They do not by themselves authenticate a peer, transport packets, predict missing remote inputs or provide game-specific command replay.

## Persistent replay envelope v1

HYR now provides `hyr_replay_encode` and `hyr_replay_decode` through `hyr/hyr_replay.h`. The codec is memory-only and uses a fixed 96-byte little-endian header with a format version, zero-reserved flags, tick rate and bounded frame/checkpoint counts, consuming-game/HYR-runtime/Reaper-policy revision identifiers, deterministic seed, world ID, initial tick/digest, payload size and CRC32.

Input records use fixed-width tick/sequence/player/button/axis fields and must be ordered by tick/player with monotonic per-player sequence numbers. State checkpoints are strictly ordered. The decoder rejects unknown versions, malformed lengths, extra bytes, invalid ordering, missing revision identifiers and checksum mismatches. It validates the full envelope before publishing caller-visible arrays; capacity errors report required counts without partially writing metadata or buffers.

The format is a persistence envelope, not a playback coordinator. The game owns command semantics and replay application; a host owns explicit file I/O. CRC32 only detects accidental corruption. It does not authenticate files or peers and is not an anti-cheat mechanism. See [HYR replay envelope v1](REPLAY_ENVELOPE_V1.md) for the exact byte layout.

## Required tests

- identical initial state plus identical ordered inputs yields identical checkpoint/final digests;
- malformed, duplicate or decreasing input sequence is rejected;
- stale entity generations do not resolve;
- overflow and over-budget catch-up do not partially mutate the live world;
- snapshot restore returns the exact stored tick state;
- replay divergence reports the first checkpoint that differs;
- host/network authentication is tested separately from the non-cryptographic state hash.