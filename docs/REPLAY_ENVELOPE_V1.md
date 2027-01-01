# HYR replay envelope v1

## Purpose and ownership

The replay envelope is a bounded persistence format for deterministic debugging, regression fixtures and offline replay tooling. HYR owns the binary envelope and byte-level validation. The consuming game owns the meaning of actions and match state. Reaper owns the versioned game-policy revision and command-admission rules. A host owns file selection and I/O; the core receives and writes caller-owned memory only.

The format does not execute scripts, load assets, open files, access the network or authenticate a peer.

## Header layout

\`HYRRP1\\0\\0\` is followed by a fixed 96-byte little-endian header:

| Offset | Width | Field |
|---:|---:|---|
| 0 | 8 | Magic \`HYRRP1\\0\\0\` |
| 8 | 4 | Format version (\`1\`) |
| 12 | 4 | Header size (\`96\`) |
| 16 | 4 | Flags (must be zero in v1) |
| 20 | 4 | Tick rate in Hz |
| 24 | 4 | Input-frame count |
| 28 | 4 | Checkpoint count |
| 32 | 8 | Game revision identifier |
| 40 | 8 | HYR runtime revision identifier |
| 48 | 8 | Reaper policy revision identifier |
| 56 | 8 | Deterministic seed |
| 64 | 8 | World identifier |
| 72 | 8 | Initial tick |
| 80 | 8 | Initial state digest |
| 88 | 4 | Payload byte count |
| 92 | 4 | CRC32 of header bytes 0–91 followed by the full payload |

The payload contains fixed-width 28-byte input frames, followed by fixed-width 16-byte checkpoints. All integers are encoded little-endian. No native C struct is written directly, so host padding and endianness do not become file semantics.

## Input-frame rules

Each frame stores tick, sequence, player ID, button bits and two signed 16-bit axes. A replay contains at most 65,536 frames and uses the same maximum of eight player slots as the current HYR input timeline. Frames are ordered by \`(tick, player_id)\`. A frame must be after the initial tick; each player sequence must be nonzero and strictly increase. There can be no duplicate \`(tick, player_id)\` pair.

## Checkpoint rules

Each checkpoint stores a tick and the corresponding non-cryptographic world-state digest. Checkpoint ticks must strictly increase and must be after the replay's initial tick. A checkpoint digest is evidence for local divergence detection, not a signature or peer identity proof.

## Bounds and failure behavior

- The v1 header is exactly 96 bytes; unknown versions, flags, magic or trailing bytes are rejected.
- At most 65,536 input frames and 65,536 checkpoints are accepted.
- The complete encoded byte count must exactly match the declared payload length.
- Invalid ordering, missing version identifiers, unsupported metadata, overflow and CRC mismatch are rejected.
- Encode does not modify the destination if its capacity is too small; it reports the required byte count.
- Decode validates the entire envelope before publishing metadata or array contents. On insufficient output capacity it reports the required element counts and leaves metadata and arrays untouched.
- CRC32 detects accidental corruption only. It is not cryptographic authentication, anti-cheat, a MAC or proof of authorship.
- The format is memory-only in HYR. A host provider is responsible for safe, explicit file I/O and durable storage policy.

## API

\`hyr_replay_encode\` serializes metadata, ordered input records and checkpoints into caller-owned bytes. \`hyr_replay_decode\` validates bytes and copies the decoded values into caller-owned output arrays. The codec does not allocate memory and does not mutate a simulation world.

## Verification

\`engine/hyr/tests/test_hyr_replay.c\` covers round-trip identity, canonical header values, capacity failures without partial output, corrupted bytes, unsupported versions, invalid metadata, duplicate frames, ordering violations and checkpoint ordering. CMake/CTest and the Zig build expose this as \`test_hyr_replay\`.