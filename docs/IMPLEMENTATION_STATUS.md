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

## Added Jolt 3D rigid-body backend

| Capability | Evidence | Scope |
|---|---|---|
| Rigid-body world with generation-checked handles | `engine/hyr/src/physics3d_jolt.cpp`, `include/hyr/hyr_physics3d.h` | Jolt 5.6.0; serialized mutation/step calls per world |
| 3D body shapes | `hyr_physics3d_create_body` | Box, sphere, capsule and convex hull (bounded to 256 input points) |
| Continuous collision detection | `BodyCreationSettings::mMotionQuality = LinearCast` | Jolt linear-cast CCD for dynamic bodies; not a claim that every arbitrary concave mesh uses CCD |
| Rigid-body constraints | `hyr_physics3d_create_fixed_joint`, `hyr_physics3d_create_hinge_joint` | Fixed and angle-limited hinge joints |
| Forces, impulses, state and ray queries | `hyr_physics3d_add_force`, `add_impulse`, `get_body_state`, `raycast` | Exposed through the HYR C ABI |
| Dependency/build integration | `engine/hyr/CMakeLists.txt` | Optional, pinned Jolt v5.6.0; `HYR_ENABLE_JOLT_PHYSICS=ON` |

## Added Recast/Detour navigation backend

| Capability | Evidence | Scope |
|---|---|---|
| Walkable mesh build from indexed triangles | `engine/hyr/src/navmesh_recast.cpp`, `include/hyr/hyr_navmesh.h` | Recast 1.6.0; slope, clearance, ledge, radius, region and contour pipeline |
| Polygon/detail mesh generation | `rcBuildPolyMesh`, `rcBuildPolyMeshDetail`, `dtCreateNavMeshData` | One single-tile navigation mesh per build |
| Nearest polygon and path query | `hyr_navmesh_closest_point`, `hyr_navmesh_find_path` | Detour corridor plus straight-path output; bounded output and query buffers |
| Dependency/build integration | `engine/hyr/CMakeLists.txt` | Optional, pinned Recast Navigation v1.6.0; `HYR_ENABLE_RECAST_NAVIGATION=ON` |

The navigation adapter currently builds a single tile from static indexed triangle geometry. Streaming/multi-tile world management, dynamic obstacle updates and crowd simulation are separate integration work.

## Reaper and Zig integration

- Reaper source under `integrations/reaper/` provides game-domain policy and schemas. Those modules do not replace native graphics, transport, filesystem, or device providers.
- `engine/hyr/zig/src/hyr.zig` provides independently tested Q16.16 and AABB conformance helpers. The C17 runtime remains the sole owner of world state.

## Verification

Focused local verification for the added native code:

- `test_pack`: strict C17 compile with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`; run passed.
- `test_pack`: AddressSanitizer + UndefinedBehaviorSanitizer build; run passed.
- `hyr-pack-cook`: strict C17 compile and end-to-end package generation for raw and RLE assets; passed.
- `test_host_linux`: strict C17 compile and run; evdev invalid-path handling, no-op privilege-drop path, spawn and process completion passed.

The full repository CMake/CTest suite and the new Jolt/Recast C++ integration build have not yet been executed in this container. GitHub Actions now has a dedicated job that configures both pinned dependencies, compiles the backend adapters and runs the native tests; merge verification requires that job to pass on the exact branch head.

## Remaining major integration work

- Hardware GPU device creation, swapchain/presentation and shader compilation across Vulkan, Direct3D 12, Metal and WebGPU. CPU draw commands/reference rendering are not a hardware backend.
- Authenticated online transport, a matchmaking service and a production rollback session coordinator.
- A full graphical scene editor and game-authoring IDE.
- Kernel-mode driver/module integration. The current Linux adapter remains user-space and least-privilege; it does not install or load kernel code.

These are not marked implemented merely because the runtime now has rendering abstractions, local rollback primitives or native OS adapter interfaces. They require their own backend code and end-to-end tests.
