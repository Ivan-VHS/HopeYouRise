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

These are implemented runtime foundations. They do not mean every feature in the broader engine blueprint is complete.

## Explicit scope boundaries

The current project does not claim:

- production Vulkan, Direct3D 12, Metal, or WebGPU rendering, a swapchain, or a shader compiler;
- a complete 3D rigid-body physics system, arbitrary-shape continuous collision detection, joints, or production navigation;
- a complete asset cooker, general asset-streaming service, scene editor, or game-authoring IDE;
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

One mutable simulation world must have exactly one authority. A game can use HYR as its world runtime or consume a read-only HYR presentation projection; the two modes must not compete for ownership.

## Build and test

The standalone native target has no mandatory third-party dependencies. From the repository root:

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Optional platform integrations should be enabled only after their providers and dependencies have been qualified.

## Repository guide

- `engine/hyr/` — standalone C17 runtime, public headers, and native tests.
- `integrations/reaper/` — Reaper-owned contracts and policy source snapshots.
- `docs/` — architecture, maturity, staged roadmap, gameplay profiles, verification, and integration boundaries.
- `provenance/` — upstream paths, revisions, license, and transfer notes.

## License and provenance

The imported HYR/Reaper source is redistributed under Apache-2.0; see [LICENSE](LICENSE). Upstream origin and file-level provenance are recorded in [provenance/SOURCES.md](provenance/SOURCES.md). External host code with a different reuse status is linked, not silently copied.

## Engineering rule

A capability is **implemented** only when its owning code, contract, failure behavior, tests, and target evidence agree. A roadmap row, descriptor, reference policy, or open integration is not proof of a working native provider.

## Search terms

C17 game engine · portable game runtime · deterministic simulation · entity management · fixed-point game loop · CPU reference renderer · AABB collision · sprite animation · game engine integration · rollback simulation primitives
