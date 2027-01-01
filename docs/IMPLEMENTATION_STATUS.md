# Implementation status and evidence

This file distinguishes code present in the imported source from contracts and future work. It is not a percentage-complete claim.

## Implemented in the imported HYR C17 source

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
| 35 bounded graphics techniques | engine/hyr/src/techniques.c; engine/hyr/include/hyr/techniques.h | Several techniques are adapted/reference CPU paths; inspect per-technique maturity |

## Added Zig conformance implementation

| Capability | Evidence location | Boundary |
|---|---|---|
| Saturating Q16.16 addition/subtraction | engine/hyr/zig/src/hyr.zig | 32-bit signed bounds; no wraparound |
| Q16.16 multiplication/division | engine/hyr/zig/src/hyr.zig | Truncation toward zero; divide-by-zero is explicit |
| Deterministic AABB contact selector | engine/hyr/zig/src/hyr.zig | Positive extents only; edge touch excluded; ties choose X |
| Independent native test workflow | .github/workflows/zig.yml | Zig 0.17.1; execution result must be observed before verification |

The Zig module is a conformance surface, not a replacement for the authoritative C17 world/runtime. CI execution is pending until a successful run is reported for the exact branch head.

## Added editor bridge and desktop authoring shell

| Capability | Evidence location | Boundary |
|---|---|---|
| Versioned C editor ABI (version 1) | engine/hyr/include/hyr/hyr_editor_bridge.h; engine/hyr/src/editor_bridge.c | Synchronous C ABI; caller-owned scene/pixel buffers; no file, window, device or audio effects |
| Native editor-session conformance test | engine/hyr/tests/test_editor_bridge.c | Covers ABI version, entity lifecycle, bounded enumeration, transform undo/redo, CPU pixel output, transactional scene load and stale-handle behavior |
| C# / Avalonia desktop shell | editor/HyrEditor/ | Connected hierarchy, inspector, CPU viewport, play/pause and scene document I/O; not full editor parity |
| Editor build workflow | .github/workflows/hyr-engine.yml | Strict C17 + ASan/UBSan + CTest, .NET restore/build/publish; exact result must be observed |

The bridge rotates world identity when a document is reset or loaded. This makes every handle from the previous document stale even if entity slot indices are reused. The C# host owns file dialogs and the pixel-buffer lifecycle; the C17 world remains the sole mutable simulation authority.

## Partial or specified

| Capability | Current state | What is still needed |
|---|---|---|
| 2.5D rendering | CPU technique primitives and descriptors | Integrated scene/render profile, visual regression and measured targets |
| 3D rendering | CPU helpers and 3D math/geometry foundations | Complete scene pipeline, materials, depth, lighting, GPU backend and target qualification |
| Physics | Limited 2D AABB response and 3D AABB contact primitives | More shapes, robust broadphase, CCD, constraints and deterministic cross-target fixtures |
| Animation | Tick-based clip player | Blend graphs, authoring, skeletal deformation and asset pipeline |
| Scene tools | Connected C# hierarchy/inspector, sprite creation/deletion, transforms, undo/redo, save/load and CPU viewport | Prefabs, component schemas, asset browser/import/streaming, animation authoring and full 3D workflows |
| Replay | Deterministic state digest, snapshots and input timeline | Versioned persistent replay product format, automated replay coordinator and cross-target certification |
| Online play | Reaper policy contracts for packets/session/authentication/storage | Trusted transport, cryptographic provider, authority service, latency/loss testing and coordinated rollback |
| Graphics pipeline | Shared render intent and CPU reference | Shader compilation, resource upload, GPU synchronization, device-loss handling and presentation provider |

## Explicitly delegated

The engine does not create windows, enumerate HID/controllers, own GPU devices, open sockets, perform filesystem discovery, launch processes, manage OS capabilities or load itself into a kernel. Those functions require a Duck user-space provider or another explicitly qualified host.

## Excluded from this repository

Creative audio generation, DSP, sample manipulation, audio-device callback runtimes and audio asset libraries are outside HYR. Keep those in VentuSample or a separately qualified external provider. This import intentionally omits the historical HYR audio implementation and audio-coupled SDL host layer.

The HopeYouRise build and release path does not depend on Python. This does not authorize deleting Python-owned files or workflows from other portfolio repositories.

## Verification status

The repository includes five imported native test programs plus the editor bridge conformance test and a CMake/CTest definition. The source test files were transferred from Reaper; exact-commit native and .NET editor CI results must be observed before verification. Do not mark the import as verified until the workflow is green on the exact branch head.
