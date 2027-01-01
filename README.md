<div align="center">

# HopeYouRise — Bounded C17 Game Engine Runtime

**A reusable runtime for deterministic simulation, world state, CPU rendering and portable game integration.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Core-C17-171717?style=for-the-badge" alt="C17 core" />
<img src="https://img.shields.io/badge/Simulation-deterministic-f0c94a?style=for-the-badge" alt="Deterministic simulation" />
<img src="https://img.shields.io/badge/Renderer-CPU%20reference-171717?style=for-the-badge" alt="CPU reference renderer" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

HopeYouRise (HYR) is a reusable, standalone game-engine project — not a game-specific application. Its bounded C17 runtime provides deterministic simulation, entity management, a CPU reference renderer, collision queries and integration contracts. Games using HYR own their characters, rules, levels, authored assets, campaigns and balance.

## Current runtime capabilities

- **World and entity foundation:** caller-owned world storage, generation-qualified entities and bounded Q16.16 fixed-step simulation.
- **Deterministic state:** stable state hashing and predictable draw-command generation.
- **CPU reference renderer:** ARGB8888 output, texture registration and bounded BMP import.
- **Collision foundations:** 2D AABB contact response and 3D AABB contact/query primitives.
- **Rendering utilities:** native CPU 2D/3D algorithms and a bounded catalogue of 35 graphics techniques.
- **Animation and scenes:** tick-based sprite animation, scene serialization and edit-command history.
- **Rollback primitives:** snapshots and input-timeline foundations for deterministic replay workflows.
- **Input runtime:** generation-safe device slots, bounded input events, action bindings, SOCD resolution and tick-indexed QCF/QCB/DP/charge recognition.
- **Fighting-game simulation:** data-driven move windows, hitbox/hurtbox/pushbox separation, clash/trade resolution, guard, hitstop, stun, cancel classes and event receipts.
- **Utility AI:** feature curves, bounded action scoring, cooldown admission, stable priority ordering and seeded tie-breaking.
- **Particles and camera rigs:** bounded runtime primitives for effects and presentation.

## Explicit scope boundaries

The current runtime does not claim to provide a complete hardware GPU renderer, a universal 3D scene editor, arbitrary-shape continuous collision detection, joints, production navigation, a complete asset cooker or streaming service, authenticated online transport, matchmaking, or a production rollback coordinator. The 2.5D and 3D paths are staged capabilities: CPU algorithms and descriptors are not a qualified hardware graphics backend.

## Ownership and integration model

| Layer | Responsibility |
|---|---|
| HopeYouRise runtime | World, entity lifecycle, fixed ticks and CPU reference rendering |
| Reaper (.rpr) | Game-domain logic, deterministic rules, gameplay extensions, build/content pipelines and conformance policy |
| DAK host integration | Explicit clock, input, session, window, surface and device providers |
| Consuming game | Roster, levels, combat rules, authored assets and balance |
| HopeYouRise Studio | C# / .NET 10 + Avalonia authoring shell through a versioned C ABI |
| VentuSample | Creative audio, DSP and assets; no HYR mixer or audio callback |

One mutable simulation world must have exactly one authority. A game can use HYR as its world runtime or consume a read-only HYR presentation projection; those ownership modes must not compete.

## Example consuming-game content

<p align="center"><img src="games/potreby/assets/archive/potreby-arena-keyart.svg" alt="Potreby consumer-game arena artwork illustrating a game that can use HopeYouRise" width="100%" /></p>
<p align="center"><sub>Scalable vector artwork from the separate Potreby consumer-game integration under <code>games/potreby/</code>; it is not presented as HopeYouRise engine UI.</sub></p>

The artwork above is part of the separate Potreby game integration located under `games/potreby/`. It demonstrates how a game can own its own roster and visual assets while using an engine runtime; it is not an engine screenshot or a claim that those assets are bundled into the generic runtime API.

## Desktop editor

HopeYouRise Studio is a C# / .NET 10 + Avalonia desktop shell connected to the C17 runtime through the versioned `hyr_editor_bridge` ABI. The current authoring slice provides a world hierarchy, sprite creation/deletion, a Q16.16 transform inspector, undo/redo, fixed-step play/pause, a CPU reference viewport and scene save/load. File pickers and scene streams are owned by the desktop host; the native runtime receives bounded buffers.

Build the native runtime and editor bridge (CMake 3.16+ and a C17 compiler):

```sh
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Build and run the desktop editor:

```sh
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

Place the platform-specific `hyr_editor_bridge` library in the editor output's `native/` directory, or set `HYR_NATIVE_LIBRARY`. See [editor/HyrEditor/README.md](editor/HyrEditor/README.md).

## Build and test

The standalone native target has no mandatory third-party dependencies. From the repository root:

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Optional Zig 0.17.1 numeric/geometry conformance:

```sh
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```


## Reaper application and conformance layer

Reaper owns engine-facing gameplay policy, deterministic rules, asset/build manifests, repository integration workflows and first-party conformance source. Run the Reaper-native contract suite with an installed Reaper toolchain:

```sh
reaper integrations/reaper/tests/portfolio_conformance.rpr
```

The suite aggregates the engine ownership contract, combat policy, runtime v2, gameplay pack and shared Q16.16 numeric fixtures. The remaining Python files are tracked in [`migration/legacy-python-surfaces.v1.json`](migration/legacy-python-surfaces.v1.json); they are migration debt, not a target runtime. The C17 engine remains the authoritative bounded real-time simulation and rendering layer.

## Repository guide

- `engine/hyr/` — standalone C17 runtime, versioned editor ABI, public headers and native tests.
- `editor/HyrEditor/` — C# / Avalonia desktop authoring shell.
- `engine/hyr/zig/` — optional Zig numeric/geometry conformance module.
- `integrations/reaper/` — Reaper-owned contracts and policy source snapshots.
- `docs/` — architecture, maturity, staged roadmap, gameplay profiles, verification and integration boundaries.
- `provenance/` — upstream paths, revisions, licences and transfer notes.

## Provenance and licensing

The imported HYR/Reaper source is redistributed under Apache-2.0; see [LICENSE](LICENSE). Upstream origin and file-level provenance are recorded in [provenance/SOURCES.md](provenance/SOURCES.md). External host code with a different reuse status is linked, not silently copied.

## Engineering rule

A capability is implemented only when its owning code, contract, failure behavior, tests and target evidence agree. A roadmap row, descriptor, reference policy or open integration is not proof of a working native provider.


HopeYouRise remains a reusable engine: Reaper owns game-domain policy and integration orchestration, while the C17 runtime owns bounded deterministic simulation and rendering primitives.

## Reaper-first architecture

Reaper (`.rpr`) is the canonical language for this repository's application logic, domain rules, workflow orchestration, validation, tests and developer tools. Native components are retained only for the documented platform, ABI, hardware, rendering, media or real-time boundaries. Python is not an accepted target dependency for shipped runtime or first-party tooling; remaining legacy paths are migration work and must be replaced behavior-first with parity evidence. See [Reaper-first architecture](docs/REAPER_FIRST_ARCHITECTURE_V1.md).


## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [License](LICENSE)

<!-- REPO_LAYOUT_START -->
## Repository Structure

| Path | Description |
| :--- | :--- |
| `src/` | Source code, core runtime, modules, apps, and platform components (7 moved) |
| `tests/` | Tests, conformance suites, benchmarks, audits, and verification evidence |
| `docs/` | Documentation, translations, architecture specs, sites, and licenses (7 moved) |
| `scripts/` | Build manifests, automation scripts, packaging, deploy, and release tooling (3 moved) |
| `config/` | Configuration files, dotfiles, contracts, schemas, policies, assets, and layout map (`config/LAYOUT_MAP.json`) (7 moved) |
| `.github/` | GitHub Actions workflows and repository automation |

> Full path mapping from the previous layout is recorded in [`config/LAYOUT_MAP.json`](config/LAYOUT_MAP.json).
<!-- REPO_LAYOUT_END -->
