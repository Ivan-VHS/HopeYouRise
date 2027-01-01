# Core architecture implementation matrix — v1

This document converts the competitive-engine doctrine into implementation evidence and a delivery sequence for HopeYouRise. Status labels distinguish executable code from design intent.

## Implemented and integrated in this increment

| Area | Evidence | Exact boundary |
|---|---|---|
| Linear/frame allocator | hyr_linear functions in engine/hyr/src/memory.c | Caller-provided memory; O(1) reset; power-of-two alignment |
| Fixed pool allocator | hyr_pool functions | O(1) free-list operations; caller-provided state bitmap; double-free detection |
| Slab size classes | hyr_slab functions | Selects the smallest fitting preinitialized pool; no OS virtual-memory reservation |
| Allocation telemetry | hyr_memory_tracker functions | Explicit fixed-capacity event journal; no global CRT hooks or automatic stack capture |
| Parallel system handoff | hyr_system_plan_dispatch | Dispatches resource-safe dependency batches to a host executor; no built-in worker pool |

## Existing engine capabilities retained

| Doctrine area | Existing evidence | Current scope |
|---|---|---|
| Deterministic core | hyr.c, replay and rollback modules | Fixed-step Q16.16, state hashing, local snapshots and input timeline |
| ECS baseline | HyrWorld, generation-qualified handles | Bounded fixed entity arrays; not archetype/chunk storage |
| System scheduling | hyr_system_graph.c | Stable topological ordering, phase ordering and read/write conflict batches |
| Stable editor ABI | editor_bridge.c, hyr_editor_bridge.h | Versioned editor bridge; not a general third-party plugin ABI |
| Scene/tooling | Scene serializer, transform history and Avalonia editor shell | Document/model bridge and editing primitives; not a complete production IDE |
| Rendering | Renderer-neutral draw list and CPU ARGB8888 reference renderer | No production GPU RHI, swapchain or compiled shader pipeline |
| Physics | 2D AABB/broadphase and optional Jolt-backed 3D build | Not a complete general-purpose rigid-body, CCD and joint suite |
| Assets | HYRPAK1 cooker/reader and import helpers | Bounded deterministic package and stream reads; not a full addressable/remote CDN pipeline |
| Navigation/particles/animation | Grid A*, deterministic particle pool and animation utilities | Bounded primitives; no complete authoring/runtime ecosystem |
| Host integration | Linux evdev/process adapter and editor bridge | No complete Windows/macOS/mobile/console HAL |
| Multiplayer | Replay and rollback primitives | No production transport, replication coordinator, matchmaking or dedicated-server stack |

## Deliberate ownership boundary

Audio DSP, mixing, sample authoring and production remain in VentuSample. HYR consumes game-domain events and audio cues through integration contracts; it does not add another audio engine.

## Delivery sequence

1. Memory and scheduling foundations — completed by this increment. Keep storage caller-owned and parallel execution host-owned.
2. ECS and command safety — add archetype/chunk storage, component metadata/versioning, cached queries and deferred structural command buffers; preserve handle validation and deterministic iteration.
3. Job runtime — add a bounded worker pool, per-worker local deques, stealing policy, explicit task dependencies and deterministic failure aggregation. Validate with stress tests and race detectors where available.
4. Plugin/runtime ABI — add version negotiation, dependency graph validation, lifecycle hooks and reload-state transfer; keep the editor bridge ABI stable.
5. RHI and render graph — begin with a renderer-neutral resource/pass contract, resource lifetime validation and a single real GPU backend; do not label the CPU renderer as GPU support.
6. Simulation and content — extend 3D physics, animation, navigation, asset streaming and build pipeline through independently tested modules.
7. Production delivery — finish platform HALs, network services, CI performance gates, crash reporting, migration policy and release evidence.

## Acceptance rules

- Every public API has input validation, a bounded failure mode and a native test.
- Deterministic simulation logic must not depend on worker completion order, pointer values or unordered-container iteration.
- Parallel batches must only contain tasks whose declared read/write resources do not conflict.
- The host executor must join a batch before a dependent batch starts and report the lowest plan-order task index on failure.
- Performance claims require repeatable measurements; unsupported platform, GPU, network and plugin claims remain marked as planned.
