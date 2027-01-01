# HYR runtime fabric adoption — 2027

This plan converts the subsystem roadmap into repository-owned implementation boundaries. It is deliberately not a promise that every row is already production-ready.

## Runtime status

| Subsystem | Current evidence | Next implementation boundary |
|---|---|---|
| Archetype/Chunk ECS | **Initial native v1 landed in this branch**: fixed component registry, SoA chunks, generation handles, migrations, queries | Integrate selected HYR systems through adapters; benchmark against legacy entity storage before changing defaults |
| Work stealing + worker pool | HYR system graph already produces deterministic topological batches; it does not execute jobs | DAK host job provider; dispatch only independent batch members; stable completion merge and deterministic barriers |
| Fibers / coroutines | No engine fiber scheduler is claimed | DAK cooperative-task runtime contract first; cancellation, stack budgets and affinity tests before engine exposure |
| Plugin ABI + hot reload | Reaper already owns IVHS native plugin ABI v1 and dynamic module loading | Reuse that ABI; HYR-specific descriptors and quiescent reload protocol; trusted modules only until sandboxing exists |
| RHI + Render Graph | HYR has CPU render commands; DAK owns native graphics providers | Define backend-neutral pass/resource graph; DAK maps it to provider barriers and resource lifetimes |
| Full GPU renderer | Not yet a complete cross-platform renderer | Qualify Vulkan/D3D12 providers first; capability gates, swapchain lifecycle and device-loss recovery; do not label CPU renderer as GPU |
| 3D physics + CCD | Optional Jolt adapter already maps `continuous_collision` to Jolt LinearCast for dynamic bodies | Add regression and stress coverage for convex hulls, CCD tunnelling, joints, filters and capacity; retain optional backend boundary |
| Network replication + multiplayer | Reaper Engine Online contract already describes lobbies, transport, RPC and authoritative replication | Bind HYR snapshot/event schemas to Reaper's service contract; no sockets, matchmaking or authentication in HYR core |
| Script runtime + IDE | Reaper owns script runtime/tooling; HYR already has an Avalonia editor bridge | Reuse Reaper runtime and current HYR editor bridge; no second IDE or script language embedded in every repository |
| Multiplatform HAL | DAK owns host/device/session boundary; HYR is provider-driven | Versioned host capabilities for input, time, threads, surfaces, storage and GPU; adapters are qualified per OS/backend |

## Ownership and integration map

- **HopeYouRise** owns engine-neutral simulation, bounded ECS storage, system graph, render command generation, scene/replay contracts and physics-facing APIs.
- **DAK** owns host lifecycle, platform abstraction, worker pool, device/surface ownership and GPU provider dispatch. It remains authoritative for the DAK-hosted game world.
- **Reaper** owns script execution, game-policy tooling, IVHS plugin ABI and the Engine Online service contract. No parallel scripting IDE is added to HYR.
- **Potreby** remains the game and gameplay authority. It may consume read-only HYR presentation snapshots; it must not create a second authoritative fight simulation.
- **Pytyliki** owns independent native-provider qualification, descriptor validation and device/asset diagnostics, not a GPU renderer.
- **OPlague** contributes driver-package/backend compatibility evidence; it does not install drivers or become a runtime graphics dependency.
- **VentuSample** owns audio and sample-generation workloads. HYR receives typed audio/asset handoff data, never an embedded mixer or audio IDE.
- **DIND** and **Noi** adapt production/media workloads to typed render or frame-processing job manifests; neither becomes an engine fork.
- **Builder-UPT** owns build-profile and platform qualification orchestration across CMake/Zig and optional Jolt.
- **SAM** owns fail-closed delivery evidence and PR gates for build/test/ABI qualification.
- **Kaskad** owns reproducible invariants, deterministic ordering notes and mathematical/benchmark evidence; claims remain conjectures until independently checked.
- **Kungen** receives only an optional content handoff boundary. Its handbook/reader remains independent; no runtime, IDE or GPU stack is added to it.

## Cross-subsystem invariants

1. HYR core remains C17 and bounded; no hidden heap allocation is introduced into the deterministic tick path.
2. A world has one explicit owner. Parallel writes require declared disjoint access and a host-provided barrier; the ECS v1 API is serialized per world.
3. The fixed-step authoritative simulation consumes stable inputs and emits stable snapshots/events. Worker completion order must never determine gameplay order.
4. Fibers are not a substitute for deterministic simulation scheduling. Coroutine suspension is forbidden inside a rollback-critical update until a deterministic continuation model is specified.
5. Plugin reload occurs only at a safe point: stop new calls, drain active calls, serialize optional state, swap module generation, restore state, then resume. No unload while code or data references remain.
6. Render graph passes declare reads/writes and resource lifetimes. Backends own barriers, queues, swapchains and device-loss recovery.
7. Jolt's floating-point 3D simulation is optional and must not be treated as cross-platform lockstep authority without a separate determinism proof.
8. Multiplayer authority, authentication and transport live in Reaper/host providers. HYR exposes versioned state/event contracts and never owns sockets.
9. HAL interfaces expose capabilities, not raw platform assumptions. Unsupported capabilities fail explicitly.
10. IDE functionality stays in the existing HYR editor and Reaper Studio; repository-specific tools receive CLI, schemas or diagnostics only where required.

## Qualification gates before status promotion

- ECS: randomized create/destroy/migrate/query tests, capacity exhaustion, stale-handle fuzzing, memory bounds, benchmark versus legacy storage.
- Scheduler: race detector, bounded queue saturation, cancellation, starvation and deterministic output-order tests.
- Fibers: stack watermarking, cancellation at safe points, leak checks and shutdown under load.
- Plugins: ABI compatibility matrix, unload/refcount stress, failed-init rollback, stale callback rejection and hot-reload recovery.
- RHI/renderer: backend conformance suite, resource lifetime validation, resize/device-loss handling, shader failure diagnostics and headless tests.
- Physics: CCD tunnelling corpus, contact/joint regression, capacity tests and optional backend build checks.
- Multiplayer: versioned packet/schema compatibility, authoritative correction, replay equivalence, disconnect/reconnect and malformed-input tests.
- HAL: per-platform host capability matrix, optional-feature discovery and no direct device access from engine-neutral code.

No subsystem moves to “production” based on a design document alone: its owning repository must provide code, automated tests and branch/CI evidence.
