# HopeYouRise — Unified Master Roadmap 2027

**Document ID:** HYR-MASTER-ROADMAP/2.0.0  
**Task:** 2027-01-01-portfolio-roadmap-auto-realization  
**Identity:** reusable, game-agnostic game engine; not a game application.

## 0. Authority and scope

This is the only combined HYR roadmap. Architecture documents, detailed subsystem specs, Reaper policy packs, consumer integration records and archives remain subordinate sources. The engine owns generic runtime and authoring capabilities. Games own characters, rules, arenas, levels, content, campaigns and balance. Reaper owns game policy and conformance. DAK owns host/session/window/device services. VentuSample owns all audio/DSP/output. Noi owns media review.

A catalog, API descriptor, editor preview, CPU reference renderer or host test is not proof of hardware rendering, platform support, full 3D, multiplayer or a released game.

## 1. Baseline and maturity

Known source baseline: bounded C17 runtime in engine/hyr; fixed-step Q16.16 simulation; generation-qualified entity handles; deterministic state digest and draw commands; CPU ARGB8888 reference renderer; scene save/load and edit history; animation; limited collision/physics; texture/package facilities; Linux host input/process helpers; input timeline; combat primitives; AI scoring; particles; camera rig; system dependency graph. C#/.NET Avalonia editor connects through a versioned synchronous C ABI. Zig 0.17.1 provides numerical/geometry conformance, not another world-state owner.

| Surface | Present bounded scope | Open boundary |
|---|---|---|
| C17 runtime | World/entities, fixed tick, render intent, CPU viewport, scene/replay primitives | Full cross-platform parity and target qualification |
| Physics | 2D AABB response, 3D AABB query helpers | General 3D rigid body, arbitrary shapes, joints and CCD |
| Rendering | CPU reference output, draw lists, textures/BMP, technique catalogue | Production Vulkan/D3D12/Metal/WebGPU, swapchain, shaders, device-loss |
| Assets | HYRPAK1 bounded deterministic cooker/reader | Signing, large-scale streaming and platform registries |
| Host | Linux evdev and bounded process helpers | Complete Windows/macOS/Linux host-provider matrix |
| Editor | Avalonia shell and versioned C ABI | Complete inspector, asset browser and animation authoring IDE |
| Replay | Fixed tick, snapshots, ordered input, replay envelope v1 | Authenticated multiplayer, rollback coordinator, anti-cheat |
| Zig | Q16.16/AABB helpers pinned by .zigversion | Production Zig runtime or alternate world state |

State digest and CRC32 detect divergence or accidental corruption; they are not cryptographic signatures, MACs or anti-cheat.

## 2. Unified 0–100 engine capability catalog

The historic ROADMAP_0_TO_100 and Reaper ENG-000…ENG-100 are dependency-ordered inventories, not a completion percentage. Preserve stable IDs, one owner, dependencies, acceptance tests and target-specific maturity.

| Range | Workstream | Required outcome |
|---|---|---|
| ENG-000–009 | Core/build/memory | Bounded containers, lifetime, strings, diagnostics, reproducible build |
| ENG-010–019 | Platform/input | Fixed tick, normalized input, buffering, device profiles and jobs |
| ENG-020–029 | Math/ECS | Fixed-point, PRNG, generations, ECS/storage/scheduling, events and tests |
| ENG-030–039 | Rendering | Render graph, buffers, assets, cameras, lights and post-process; provider separately qualified |
| ENG-040–049 | Physics/combat | Collision phases, hit/hurt/push boxes, arena bounds, sweeps, bounce and hitstop |
| ENG-050–059 | Animation | Skeleton/blending, sprite frame data, atlases, IK, events, particles and camera motion |
| ENG-060–069 | Audio boundary | Engine emits events/intents only; actual DSP/mixer/output belongs to VentuSample |
| ENG-070–079 | Assets/UI | Pack lifecycle, async resource contract, localization, fonts, UI and saves |
| ENG-080–089 | Netcode/scripting | Transport, time sync, snapshots, rollback policy, replay, scripts, AI and mod boundary |
| ENG-090–100 | Optimize/ship | Profiling, culling, stress/soak, 60 FPS qualification, CI, telemetry and release |

Original spreadsheet statuses and percentage labels are not runtime evidence.

## 3. Delivery programme P0–P9

**P0 Runtime invariants:** entity generations, checked arithmetic, fixed tick, quotas, digest and lifecycle. Gate: overflow, stale handle, invalid tick, allocation failure and deterministic-hash tests.

**P1 Simulation/physics:** fixed-point math, spatial queries, contact ordering, shapes, broad/narrow phase, constraints and CCD. Gate: seeded property tests, boundary/tunnelling cases and cross-build fixtures.

**P2 Rendering/assets:** CPU renderer parity, render-intent model, resource lifetime, pixel formats, texture import and deterministic packages. Define vendor-neutral provider ABI before hardware backend. Gate: image goldens, malformed assets, resize/device-loss/recovery and frame receipts.

**P3 Input/scenes/animation:** normalized keyboard/gamepad/pointer, hotplug/focus generation, action maps, fixed-tick animation, clip events, scene serialization and edit-history migration. Gate: ordering, stale-device, replay and round-trip fixtures.

**P4 AI/navigation:** deterministic utility scoring, action/resource budgets, navigation graph and future behavior-tree authoring. Gate: seeded decisions, quotas and fairness review.

**P5 Replay/rollback:** canonical replay identity, version compatibility, input order, checkpoint restore, first-divergence reporting and bounded local rollback. Authenticated transport is external. Gate: corruption, truncation, incompatible revision and duplicate sequence tests.

**P6 Editor/content:** scene/component inspector, asset browser, bounded import queue, thumbnails, prefab/variant, hot reload, animation timeline and Reaper diagnostics/debugger. Gate: real desktop workflows, accessibility, recovery and ABI tests.

**P7 Platform qualification:** clock/input/window/surface/file/process providers, explicit capabilities, cross-platform builds and real hardware renderer only after provider tests. Gate: target matrix, exact logs and lifecycle evidence.

**P8 Consumer integration:** Reaper, DAK, Potreby, VentuSample event/audio handoff, Builder-UPT receipts, SAM release evidence, Noi visual review and Kaskad numeric fixtures. Gate: producer/consumer conformance on pinned revisions.

**P9 Production release:** CMake/CTest, ASan/UBSan, fuzz/stress/soak, clean-machine install, provenance/licenses and exact-target receipts. Gate: reviewed support matrix and approval.

## 4. Editor and native runtime workstreams

1. Keep one C17 world state and one versioned editor bridge; never create a C# mirror world.
2. Complete scene/project documents, transactional save/load, recovery and dirty-state semantics.
3. Build hierarchy/inspector/property schema, asset browser and bounded import queue.
4. Complete deterministic animation timeline, event authoring, frame scrub and replay overlay.
5. Add render-provider ABI, GPU resource lifecycle, resize/device-loss and shader build/reflection.
6. Extend 2.5D then 3D with real geometry, camera, materials, collision and visual regression.
7. Add host input/window/surface providers; focus loss/hotplug clears held input.
8. Add diagnostics, profiling, allocation metrics and honest unknown values for unavailable hardware.
9. Package engine builds separately from consuming games; version ABI and preserve reproducible recipes.

## 5. Potreby consumer boundary

Potreby remains its own game and authority for roster, fighters, moves, arenas, plans/round flow, campaign, saves and balance. HYR may provide generic render/input/asset/replay facilities through a pinned ABI and validated snapshot. No Potreby resolver or game-specific content belongs in engine core. The intended external-world presentation adapter is deferred pending public API and CMake reconciliation; do not claim a live integration until evidence exists.

## 6. Portfolio ownership

- Reaper: language, gameplay policy, source/IR semantics and conformance.
- DAK: user-space OS session, window/surface, process and device providers; no kernel coupling from HYR.
- Pytyliki: optional native mechanisms/measurements, no duplicate engine.
- OPlague: read-only device/package evidence, not renderer authority.
- VentuSample: DSP, sample packs, mixing and audio output; HYR emits events/intents only.
- Kaskad: exact fixed-point/numeric research fixtures.
- DIND: video/animation/render-job planning; Noi: media playback/review.
- Builder-UPT: bounded local build execution and artifact receipts; SAM: GitHub PR/review/merge reconciliation.

## 7. Source register

- docs/ROADMAP.md — deterministic core/editor, authoring, rendering, world systems and portfolio release.
- docs/ROADMAP_0_TO_100.md — ten capability ranges, not a completion percentage.
- docs/ARCHITECTURE.md and docs/ARCHITECTURE_V2.md — runtime/editor/host boundaries.
- docs/IMPLEMENTATION_STATUS.md — source-backed subset and limitations.
- docs/HYR_ENGINE_PORTFOLIO_DELIVERY_V1.md — C17 import, Reaper policy and evidence inventory.
- docs/DETERMINISM_AND_REPLAY.md and docs/REPLAY_ENVELOPE_V1.md — time, identity, replay and rollback boundaries.
- docs/HYR_ZIG_NATIVE_PROFILE_V1.md — optional Zig conformance lane.
- docs/COMPATIBILITY_AND_LAUNCH.md — external launch and compatibility providers.
- docs/HYR_EDITOR_PORTFOLIO_DELIVERY_V1.md and docs/SOURCE/HOPE_YOU_RISE_* — editor and engine architecture.
- docs/archive/HYR_ENGINE_V1.md, V2 and archive/chatgpt-library — historical generations and old concepts.
- docs/research/HYBRID_2D_25D_3D_BLUEPRINT_EXTRACT.md — research input.
- docs/integrations/REAPER.md, POTREBY.md, DAK_OS.md and src/integrations — peer contracts.
- src/games/potreby/docs — separate consumer-game content.
- docs/CONTRIBUTING.md and docs/SECURITY.md — development and safety rules.

## 8. Verification

Native C17 lane:
    cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/hyr --parallel
    ctest --test-dir build/hyr --output-on-failure

Optional Zig lane:
    zig fmt --check engine/hyr/zig/src/hyr.zig
    zig test engine/hyr/zig/src/hyr.zig

Editor lane:
    dotnet build src/editor/HyrEditor/HyrEditor.csproj -c Release

Reaper conformance (in Reaper environment only):
    reaper src/integrations/reaper/tests/portfolio_conformance.rpr
    reaper src/integrations/reaper/tests/game_engine_roadmap_100.rpr

These are candidate commands from project docs, not current pass claims. Record target, toolchain, exact SHA, command, exit code and artifact digest.

## 9. Maintenance and promotion

Every item needs stable ID, owner, source, dependency, acceptance gate and status. Keep projections synchronized. Update provider and consumer tests together. Retain old implementation until parity. Promote to verified only with exact SHA, named platform, CI/run logs and output digest. Historical docs remain available as provenance.

## 11. Complete legacy planning-source inventory

The following source paths were present in this repository tree when this master was rebuilt. Their requirements, architecture decisions, lists and acceptance constraints are consolidated in the master sections above. They remain available as detailed source/history; their original maturity words are not implementation evidence. If a source changes, update this inventory and the relevant master requirement together.

- docs/ARCHITECTURE.md
- docs/ARCHITECTURE_V2.md
- docs/IMPLEMENTATION_STATUS.md
- docs/REAPER_FIRST_ARCHITECTURE_V1.md
- docs/ROADMAP.md
- docs/ROADMAP_0_TO_100.md
- docs/archive/chatgpt-library/POTREBY_ROADMAP.md
- docs/source/HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md
- docs/source/HOPE_YOU_RISE_TECHNOLOGY_ROADMAP_V1.md
