# Implementation status and evidence

This file records executable code and the exact scope of each subsystem.

## Core C17 runtime

| Capability | Evidence | Scope |
|---|---|---|
| Fixed-capacity world and generation-qualified entity lifecycle | `engine/hyr/src/hyr.c`, `include/hyr/hyr.h` | Bounded entity count; caller-owned state |
| Fixed-step Q16.16 simulation and state hashing | `engine/hyr/src/hyr.c` | Deterministic tick processing and divergence digest |
| CPU ARGB8888 reference renderer and draw commands | `engine/hyr/src/render.c` | CPU rendering path |
| 2D AABB contact response and 3D AABB queries | `engine/hyr/src/physics.c`, `src/collision.c` | Limited geometry; not general 3D rigid-body simulation |
| Scene serialization and transform edit history | `engine/hyr/src/scene.c` | Versioned save/load and bounded undo/redo model |
| Snapshot ring and ordered input timeline | `engine/hyr/src/rollback.c` | Local rollback primitives; no network coordinator |
| Animation, texture import and CPU rendering utilities | `src/animation.c`, `src/texture_import.c`, `src/render_plus.c`, `src/techniques.c` | Bounded CPU/runtime features |

## Added native asset pipeline

| Capability | Evidence | Scope |
|---|---|---|
| Deterministic HYRPAK1 package cooker | `engine/hyr/src/pack.c`, `tools/hyr_pack_cook.c` | Up to 256 inputs; path validation; stable sort and IDs; RLE selected only when smaller |
| Package directory validation | `hyr_pack_open` | Validates magic/version, entry count, names, canonical paths, IDs, payload bounds, duplicate entries and overlaps |
| Asset integrity | `hyr_pack_crc32`, `hyr_pack_read`, `hyr_pack_stream_verify` | CRC32 detects accidental corruption; it is not a cryptographic signature |
| Range-based asset reads | `hyr_pack_read_range`, `hyr_pack_stream_read_range` | Callback-backed reads; compressed assets decoded through a bounded scratch buffer |
| Cooker CLI | `engine/hyr/tools/hyr_pack_cook.c` | `OUTPUT.pack NAME=FILE [...]`; writes a temporary output before rename |

The package layer is integrated into CMake as `hyr`; the cooker is installed as `hyr-pack-cook`.

## Added Linux host adapter

| Capability | Evidence | Scope |
|---|---|---|
| Native input polling | `engine/hyr/src/host_linux.c`, `include/hyr/hyr_host_linux.h` | Linux evdev character devices; nonblocking read and bounded queue |
| Device event recovery signal | `hyr_linux_input_poll` | Detects `SYN_DROPPED`; increments a dropped-event counter and resets the local queue |
| Process launcher | `hyr_linux_process_spawn` | `posix_spawnp`, explicit argv, no shell command construction |
| Process supervision primitives | `hyr_linux_process_poll`, `hyr_linux_process_terminate` | WNOHANG status polling and SIGTERM request |
| Least-privilege transition | `hyr_linux_drop_privileges` | Root may clear supplementary groups and drop UID/GID; no privilege elevation |

These Linux functions compile into HYR only on Linux. The process API does not provide a job scheduler, sandbox, service manager, or Windows/macOS implementation.

## Reaper and Zig integration

- Reaper source under `integrations/reaper/` provides game-domain policy and schemas. Those modules do not replace native graphics, transport, filesystem, or device providers.
- `engine/hyr/zig/src/hyr.zig` provides independently tested Q16.16 and AABB conformance helpers. The C17 runtime remains the sole owner of world state.

## Verification

Focused local verification for the added native code:

- `test_pack`: strict C17 compile with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`; run passed.
- `test_pack`: AddressSanitizer + UndefinedBehaviorSanitizer build; run passed.
- `hyr-pack-cook`: strict C17 compile and end-to-end package generation for raw and RLE assets; passed.
- `test_host_linux`: strict C17 compile and run; evdev invalid-path handling, no-op privilege-drop path, spawn and process completion passed.

The full repository CMake/CTest suite has not yet been run in this execution environment. CI must be green on the branch head before merge.

## Still requiring major native integration

The repository now has real asset cooking/streaming and Linux host services. The following are not yet completed by these changes and must not be implied by the new modules:

- a full GPU device renderer, swapchain lifecycle, shader compiler and presentation integration across Vulkan, Direct3D 12, Metal and WebGPU;
- general 3D rigid-body simulation with arbitrary-shape continuous collision detection and production joint constraints;
- Recast/Detour production navigation mesh build, streaming and path-query integration;
- authenticated online transport, public matchmaking and a coordinated rollback session service;
- a full visual scene editor and complete game-authoring IDE;
- kernel modules or privileged drivers.

These are next engineering integrations, not reasons to withhold or mislabel the subsystems already implemented.

## Added persistent replay envelope (HYRRP1)

| Capability | Evidence | Scope |
|---|---|---|
| Versioned little-endian replay header | `engine/hyr/include/hyr/hyr_replay.h`, `engine/hyr/src/replay.c` | Fixed 96-byte header with tick rate, game/runtime/Reaper policy revisions, deterministic seed, world ID, initial tick and initial state digest |
| Ordered input records and checkpoints | `hyr_replay_encode`, `hyr_replay_decode` | Bounded caller-owned buffers; 65,536 maximum input frames and checkpoints; ordered by tick/player and strictly increasing per-player sequence |
| Corruption detection | HYRRP1 CRC32 | Detects accidental corruption only; not authenticity, identity, MAC or anti-cheat |
| Replay regression tests | `engine/hyr/tests/test_hyr_replay.c` | Round-trip, signed axis extrema, buffer bounds/no partial output, invalid versions, corrupted bytes and ordering failures |
| Build integration | `engine/hyr/CMakeLists.txt`, root `build.zig` | CMake/CTest and a native Zig C17 library/test graph; CMake remains available |

The replay codec is memory-only: it does not allocate, access files, open sockets or mutate a world. Duck owns explicit host file I/O; Reaper owns revision and command admission; Potreby (or another consumer) owns game-state replay semantics. Audio buffers remain outside the replay format.

Focused replay-codec verification passed with strict C17 warnings treated as errors and with AddressSanitizer/UndefinedBehaviorSanitizer. The full repository CMake/CTest suite, Reaper policy suite and Zig build/test still require execution on the exact PR head. The local environment did not have Zig installed.
