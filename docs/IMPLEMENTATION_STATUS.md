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

## Added deterministic motion property tracks

| Capability | Evidence | Scope |
|---|---|---|
| Versioned immutable clip view | `src/engine/hyr/include/hyr/hyr_motion.h` | Caller-owned arrays, schema v1, bounded to 4,096 tracks and 65,536 keys |
| Property binding | `HyrMotionTrack` | Stable nonzero track/target/property IDs; one writer per target/property in a clip |
| Fixed-point values | `HyrMotionKey`, `HyrMotionSample` | One to four signed Q16.16 components per property |
| Interpolation | `src/engine/hyr/src/motion.c` | Step, Linear and fixed-point Smoothstep with integer tick time |
| Validation and evaluation | `hyr_motion_clip_validate`, `hyr_motion_evaluate`, `hyr_motion_evaluate_validated` | Ordered unique key times, schema/range checks, binary key lookup and clamped endpoints; validate immutable clips once, then use the bounded hot-loop path |
| Atomic output contract | `hyr_motion_evaluate` | Reports required sample count and leaves output unchanged on invalid input or a short buffer |
| Focused tests | `src/engine/hyr/tests/test_motion.c` | Scalar/vector tracks, clamping, extreme numeric values, invalid schemas, atomic capacity behavior and repeat determinism |

The new evaluator is a runtime foundation for 2D/3D property animation, not yet an editor timeline, serializer, rig/skeleton system or GPU animation path. The source and focused test were compiled locally with strict C17 warnings and with AddressSanitizer/UndefinedBehaviorSanitizer; the full repository CMake/CTest suite has not been run here.

## Optional Jolt 3D rigid-body backend

| Capability | Evidence | Scope |
|---|---|---|
| Jolt 5.6.0 C-ABI adapter | `src/engine/hyr/src/physics3d_jolt.cpp`, `src/engine/hyr/include/hyr/hyr_physics3d.h` | Optional C++17 provider; off in the default build |
| Body types and shapes | `hyr_physics3d_create_body` | Static, kinematic and dynamic; box, sphere, capsule and convex hull |
| Constraints | `hyr_physics3d_create_fixed_joint`, `hyr_physics3d_create_hinge_joint` | Fixed and hinge joints only in the current public C API |
| Queries and CCD | `hyr_physics3d_raycast`, `continuous_collision` | Raycast and Jolt linear-cast CCD option for dynamic bodies |
| Focused provider test | `src/engine/hyr/tests/test_physics3d.cpp` | Built only when `HYR_ENABLE_JOLT_PHYSICS=ON` |

The default CMake configuration does not enable Jolt. The opt-in configuration downloads Jolt 5.6.0 and compiles this provider as C++17. Source presence and a test target are not a recorded pass on this branch: the opt-in build/test still needs exact-commit verification on each supported toolchain. Do not infer cross-platform deterministic simulation, arbitrary-shape CCD, production character-controller coverage or rollback/lockstep suitability from this adapter.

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


## Added deterministic gameplay and runtime modules

| Capability | Evidence | Boundary |
|---|---|---|
| Host-normalized input events, device generations, action binding, axis arbitration and SOCD | `engine/hyr/src/input.c`, `engine/hyr/include/hyr/hyr_input.h` | No raw HID polling; a host submits timestamped events |
| Motion command recognition | `hyr_input_motion_matches` | Tick history for QCF/QCB/DP and charge motions; command policy remains game-configurable |
| Data-driven fighting-game move phases | `hyr_combat.c`, `hyr_combat.h` | Bounded move table; consuming game owns moves, health, rounds and balance |
| Hitbox/hurtbox contact, pushbox separation and clash/trade receipts | `hyr_combat.c` | Fixed-point axis-aligned geometry; not a full 3D character controller |
| Guard, hitstop, hitstun, blockstun, knockdown and cancel-class admission | `hyr_combat.c` | Combat events are emitted in a caller-provided bounded buffer |
| Utility action scoring and deterministic tie-breaking | `hyr_ai.c`, `hyr_ai.h` | Bounded feature planner, not a full behavior-tree authoring system |
| Fixed-capacity particle pool and tick simulation | `hyr_particles.c`, `hyr_particles.h` | 1,024 slots, Q16.16 integration, seeded spawn and atomic overflow handling |
| Group-follow camera rig | `hyr_camera_rig.c`, `hyr_camera_rig.h` | Viewport-fit zoom, deadzone, smoothing, bounds and deterministic shake |
| Deterministic system dependency graph | `hyr_system_graph.c`, `hyr_system_graph.h` | Stable topological ordering and resource-conflict batches; host owns actual worker execution |

## Test additions

`engine/hyr/tests/test_runtime_expansion.c` exercises input history and device generations, charge/SOCD recognition, combat hit/block/clash/pushbox behavior, short-event-buffer atomicity, utility AI selection/cooldown/tie determinism, particle lifetime and overflow, camera framing/shake, and system ordering/cycle rejection.

The existing `hyr_pack.c` / `hyr_pack.h` implementation remains the authoritative HYRPAK1 cooker and streaming reader; this expansion does not add a competing pack format. Existing editor bridge, replay, and Linux host modules are retained and integrated in the same CMake target list.

## Added 2D broadphase candidate generation

| Capability | Evidence | Boundary |
|---|---|---|
| Sweep-and-prune AABB broadphase | `engine/hyr/src/broadphase.c`, `engine/hyr/include/hyr/hyr_broadphase.h` | Fixed 256 collider slots; stable ordering by min-X/entity/generation |
| Symmetric category/mask filtering | `hyr_broadphase_build_pairs` | Produces candidates only; narrow phase/game rules make final contact decisions |
| Generation-qualified collider lifecycle | `hyr_broadphase_add/update/remove` | Stale generations are rejected |
| Bounded spatial AABB query | `hyr_broadphase_query` | Returns sorted entity IDs; short buffers do not receive partial results |

The broadphase emits up to 32,640 candidate pairs for the configured 256-collider maximum. It does not apply damage, move bodies, or claim continuous collision detection.


## Added deterministic grid navigation

| Capability | Evidence | Boundary |
|---|---|---|
| Bounded A* grid search | `engine/hyr/src/navgrid.c`, `engine/hyr/include/hyr/hyr_navgrid.h` | Maximum 64×64 cells; no heap allocation |
| Integer traversal cost and deterministic tie-breaking | `hyr_nav_find_path` | Fixed neighbour order and stable heap comparator |
| 4-way and 8-way movement | `hyr_nav_find_path` | Diagonal movement rejects corner cutting |
| All-or-nothing path output | `hyr_nav_find_path` | Short output buffers report required nodes without partial path writes |

The navigation primitive returns linear cell IDs and total integer path cost. It does not own actor steering, dynamic obstacle prediction, navigation meshes, crowd simulation or game-specific AI decisions.


## Added deterministic grid navigation

| Capability | Evidence | Boundary |
|---|---|---|
| Bounded A* grid search | `engine/hyr/src/navgrid.c`, `engine/hyr/include/hyr/hyr_navgrid.h` | Maximum 64×64 cells; no heap allocation |
| Integer traversal cost and deterministic tie-breaking | `hyr_nav_find_path` | Fixed neighbour order and stable heap comparator |
| 4-way and 8-way movement | `hyr_nav_find_path` | Diagonal movement rejects corner cutting |
| All-or-nothing path output | `hyr_nav_find_path` | Short output buffers report required nodes without partial path writes |

The navigation primitive returns linear cell IDs and total integer path cost. It does not own actor steering, dynamic obstacle prediction, navigation meshes, crowd simulation or game-specific AI decisions.

## Added deterministic event bus

| Capability | Evidence | Boundary |
|---|---|---|
| Fixed-capacity tick-ordered event queue | `engine/hyr/src/event_bus.c`, `engine/hyr/include/hyr/hyr_event_bus.h` | 256 events; no dynamic allocation |
| Monotonic sequence and source generation | `hyr_event_publish` | Nondecreasing tick order; events at or before a drained tick are rejected |
| Correlation and bounded payload | `HyrEvent` | 32-byte inline payload; no raw pointers |
| Atomic drain-through-tick | `hyr_event_drain_through` | Short buffers do not partially consume queued events |

The event bus transports immutable event records between runtime/game systems. It does not dispatch callbacks, perform network I/O or provide audio/device delivery. Consumers still own interpretation and capability checks.
