# HopeYouRise — Bounded C17 Game Engine Runtime

> A reusable, standalone game-runtime foundation for deterministic simulation, entity management, CPU rendering, collision queries, and portable game integration.

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

HopeYouRise (HYR) is a reusable engine project, not a game-specific product. HYR is a bounded C17 runtime; consuming games own their characters, rules, levels, authored assets, campaigns, and balance. This separation keeps engine primitives portable and game-domain decisions with the game.

## Current runtime capabilities

- **World and entity foundation:** caller-owned world storage, generation-qualified entities, and bounded Q16.16 fixed-step simulation.
- **Deterministic state:** stable state hashing and predictable draw-command generation.
- **CPU reference renderer:** ARGB8888 output with texture registration and bounded BMP import.
- **Collision foundations:** 2D AABB contact response and 3D AABB contact/query primitives.
- **Rendering utilities:** native CPU 2D/3D algorithms and a bounded catalogue of 35 graphics techniques.
- **Animation and scenes:** tick-based sprite animation, scene serialization, and edit-command history.
- **Rollback primitives:** snapshots and input-timeline foundations for deterministic replay workflows.
- **Input runtime:** generation-safe device slots, bounded input events, action bindings, SOCD resolution and tick-indexed QCF/QCB/DP/charge recognition.
- **Fighting-game simulation:** data-driven move windows, hitbox/hurtbox/pushbox separation, clash/trade resolution, guard, hitstop, stun, cancel classes and event receipts.
- **Utility AI:** feature curves, bounded action scoring, cooldown admission, stable priority ordering and seeded tie-breaking.
- **Particles and camera rigs:** fixed-capacity Q16.16 particle simulation, stable draw projection, group framing, deadzones, bounds and deterministic shake.
- **System scheduling:** deterministic dependency graph, fixed phases, read/write conflict serialization and host-ready execution batches.
- **2D broadphase:** bounded sweep-and-prune AABB candidates, symmetric category/mask filters, generation-qualified pairs and deterministic spatial queries.
- **Navigation:** fixed-workspace integer-cost A*, 4/8-neighbour movement, stable tie-breaking, traversal costs and no diagonal corner-cutting.
- **Event bus:** bounded tick-ordered event queue, monotonic sequence IDs, correlation/source generations and all-or-nothing event draining.

These are implemented runtime foundations. They do not mean every feature in the broader engine blueprint is complete.

## Explicit scope boundaries

The current project does not claim:

- production Vulkan, Direct3D 12, Metal, or WebGPU rendering, a swapchain, or a shader compiler;
- a complete 3D rigid-body physics system, arbitrary-shape continuous collision detection, joints, or production navigation;
- a complete asset cooker, general asset-streaming service, full authoring suite, or parity with mature commercial editors;
- authenticated online transport, matchmaking, or a production rollback coordinator;
- operating-system privileges, kernel modules, built-in device polling, or a process launcher.

The 2.5D and 3D paths are staged capabilities. CPU algorithms and descriptors must not be confused with a qualified hardware graphics backend.

## Ownership and integration model

| Layer | Owner | Responsibility |
|---|---|---|
| World, entity lifecycle, fixed ticks, CPU reference rendering | HYR | Standalone C17 runtime |
| Game-domain rules, deterministic policy, command and replay contracts | Reaper | `.rpr` policy modules and validation |
| Clock, input, session, window, surface, and device providers | Duck host integration | Explicit user-space adapters |
| Roster, levels, combat rules, authored assets, and balance | Consuming game | Authoritative application state |
| Desktop authoring UI | HopeYouRise Studio | C# / .NET 10 + Avalonia through a versioned C ABI |
| Numerical/geometry conformance helpers | HYR Zig module | Pure checks only; no second world or simulation owner |
| Creative audio, DSP and assets | VentuSample | Semantic cue consumer; no HYR mixer or audio callback |

One mutable simulation world must have exactly one authority. A game can use HYR as its world runtime or consume a read-only HYR presentation projection; the two modes must not compete for ownership.

## Desktop editor

HopeYouRise Studio is a C# / .NET 10 + Avalonia desktop shell connected to the C17 runtime through the versioned `hyr_editor_bridge` ABI. The current authoring slice provides a world hierarchy, sprite creation/deletion, a Q16.16 transform inspector, undo/redo, fixed-step play/pause, a CPU reference viewport and scene save/load. File pickers and scene streams are owned by the desktop host; the native runtime receives only bounded buffers.

Build the native runtime and editor bridge:

Requirements: CMake 3.16+ and a C17 compiler.

~~~sh
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Build and run the desktop editor:

~~~sh
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
~~~

Place the platform-specific `hyr_editor_bridge` library in the editor output's `native/` directory, or set `HYR_NATIVE_LIBRARY`. See [editor/HyrEditor/README.md](editor/HyrEditor/README.md).

## Build and test

The standalone native target has no mandatory third-party dependencies. From the repository root:

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure

# Optional Zig 0.17.1 numeric/geometry conformance
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

Optional platform integrations should be enabled only after their providers and dependencies have been qualified. A real public-header consumer smoke test is built as `hyr-minimal-game`; see [the consumer quickstart](docs/ENGINE_CONSUMER_QUICKSTART.md).

## Repository guide

- `engine/hyr/` — standalone C17 runtime, versioned editor ABI, public headers, and native tests.
- `editor/HyrEditor/` — C# / Avalonia desktop authoring shell.
- `engine/hyr/zig/` — optional Zig numeric/geometry conformance module.
- `integrations/reaper/` — Reaper-owned contracts and policy source snapshots.
- `docs/` — architecture, maturity, staged roadmap, gameplay profiles, verification, and integration boundaries.
- `provenance/` — upstream paths, revisions, license, and transfer notes.

## Provenance

The imported HYR/Reaper source is redistributed under Apache-2.0; see [LICENSE](LICENSE). Upstream origin and file-level provenance are recorded in [provenance/SOURCES.md](provenance/SOURCES.md). External host code with a different reuse status is linked, not silently copied.

## Engineering rule

A capability is **implemented** only when its owning code, contract, failure behavior, tests, and target evidence agree. A roadmap row, descriptor, reference policy, or open integration is not proof of a working native provider.

## Search terms

C17 game engine · portable game runtime · deterministic simulation · entity management · fixed-point game loop · CPU reference renderer · AABB collision · sprite animation · game engine integration · rollback simulation primitives

## Complete 13-repository source archive

The full source archive keeps HopeYouRise at its root and places complete current working-tree snapshots of the 12 companion repositories under \`portfolio/\`. Native languages, Python tools, tests, docs, media/game assets, and each project's licences remain with their owning source tree. Git history and generated build/cache folders are excluded.

The packager validates Reaper's 13-repository work order and every local task manifest, pins exact upstream main commits (including SHA-1 and SHA-256 repositories), resolves submodules and Git LFS, and writes per-file SHA-256 checksums.

- [Archive build contract](docs/PORTFOLIO_ARCHIVE.md)
- [Chat development catalog](docs/CHAT_DEVELOPMENT_CATALOG.md)
- [Run the full-source archive workflow](https://github.com/Ivan-VHS/HopeYouRise/actions/workflows/portfolio-bundle.yml)

The resulting GitHub Actions artifact is named \`HopeYouRise-Full-Portfolio\`.
