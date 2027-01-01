# Implementation status and evidence

This file distinguishes code present in the imported source from contracts and future work. It is not a percentage-complete claim.

## Implemented in the HYR C17 source

| Capability | Evidence location | Boundary |
|---|---|---|
| Caller-owned fixed-capacity world and entity lifecycle | engine/hyr/src/hyr.c; engine/hyr/include/hyr/hyr.h | Bounded runtime; handles include world/slot generations |
| Fixed-step Q16.16 integration | engine/hyr/src/hyr.c | Authoritative ticks; bounded catch-up and overflow checks |
| Canonical world-state digest | engine/hyr/src/hyr.c | Deterministic divergence evidence, not authentication |
| Texture registry and shared draw-command generation | engine/hyr/src/hyr.c; engine/hyr/src/render.c | Host-owned immutable pixel memory |
| CPU ARGB8888 software renderer | engine/hyr/src/render.c | Reference renderer; not a production GPU backend |
| Bounded BMP-to-ARGB8888 import | engine/hyr/src/texture_import.c | In-memory decode into caller-provided buffers; no file I/O |
| 2D AABB contact response | engine/hyr/src/physics.c | Limited solver, not general 2D/3D rigid-body physics |
| 3D AABB geometry/contact foundation | engine/hyr/src/collision.c | Bounded AABB contact/query primitives only |
| Native CPU rendering helpers and 2D/3D math | engine/hyr/src/render_plus.c | CPU-side algorithms; not a hardware renderer |
| Tick-based clip playback | engine/hyr/src/animation.c | Bounded sprite animation clock, not a full skeletal graph |
| Scene save/load and transform edit history | engine/hyr/src/scene.c | Versioned binary format and bounded command history |
| Snapshot ring and ordered input timeline | engine/hyr/src/rollback.c | Local deterministic primitives; not public online rollback |
| **Persistent replay envelope v1** | engine/hyr/src/replay.c; engine/hyr/include/hyr/hyr_replay.h | Bounded little-endian memory codec with game/runtime/policy revisions, seed, initial digest, ordered inputs, checkpoints and CRC32; CRC is not authentication |
| 35 bounded graphics techniques | engine/hyr/src/techniques.c; engine/hyr/include/hyr/techniques.h | Several techniques are adapted/reference CPU paths; inspect per-technique maturity |

## Partial or specified

| Capability | Current state | What is still needed |
|---|---|---|
| 2.5D rendering | CPU technique primitives and descriptors | Integrated scene/render profile, visual regression and measured targets |
| 3D rendering | CPU helpers and 3D math/geometry foundations | Complete scene pipeline, materials, depth, lighting, GPU backend and target qualification |
| Physics | Limited 2D AABB response and 3D AABB contact primitives | More shapes, robust broadphase, CCD, constraints and deterministic cross-target fixtures |
| Animation | Tick-based clip player | Blend graphs, authoring, skeletal deformation and asset pipeline |
| Scene tools | Save/load and transform undo/redo model | Complete editor UI, inspector, hierarchy and asset browser |
| Replay | Versioned memory envelope codec plus state digest, snapshots and input timeline | Host-owned file adapter, playback coordinator, checkpoint divergence reporting and cross-target certification |
| Online play | Reaper policy contracts for packets/session/authentication/storage | Trusted transport, cryptographic provider, authority service, latency/loss testing and coordinated rollback |
| Graphics pipeline | Shared render intent and CPU reference | Shader compilation, resource upload, GPU synchronization, device-loss handling and presentation provider |

## Explicitly delegated

The engine does not create windows, enumerate HID/controllers, own GPU devices, open sockets, perform filesystem discovery, launch processes, manage OS capabilities or load itself into a kernel. Those functions require a Duck user-space provider or another explicitly qualified host.

## Excluded from this repository

Creative audio generation, DSP, sample manipulation, audio-device callback runtimes and audio asset libraries are outside HYR. Keep those in VentuSample or a separately qualified external provider. This import intentionally omits the historical HYR audio implementation and audio-coupled SDL host layer.

## Build and verification status

CMake/CTest now includes six native test executables, including \`test_hyr_replay\`. The repository also has a Zig build graph for the C17 library and native test targets. The current execution container does not have Zig installed, so \`zig build\` has not been run here. The new replay codec and test were compiled directly with a strict C17 compiler (\`-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror\`) and passed both a normal run and an AddressSanitizer/UndefinedBehaviorSanitizer run in a focused harness. The complete repository CMake/CTest suite and GitHub Actions results still require confirmation on the exact branch head; do not call them verified until those checks are green.