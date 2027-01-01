<!-- HopeYouRise README · English · top-tier repository identity v1 -->
<!-- HopeYouRise / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="HopeYouRise editorial identity cover" width="100%" />
<h1>HopeYouRise — Reusable C17 Game Engine</h1>
<p><strong>Deterministic simulation, bounded runtime primitives and portable game integration.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## Overview

HopeYouRise (HYR) is a reusable, standalone game-engine project — not a game-specific application. Its bounded C17 runtime provides deterministic simulation, entity management, a CPU reference renderer, collision queries and integration contracts. Games using HYR own their characters, rules, levels, authored assets, campaigns and balance.

## Runtime capabilities

- World and entity foundation: caller-owned world storage, generation-qualified entities and bounded Q16.16 fixed-step simulation.
- Deterministic state: stable state hashing and predictable draw-command generation.
- CPU reference renderer: ARGB8888 output, texture registration and bounded BMP import.
- Collision foundations: 2D AABB contact response and 3D AABB contact/query primitives.
- Rendering utilities: native CPU 2D/3D algorithms and a bounded catalogue of 35 graphics techniques.
- Animation and scenes: tick-based sprite animation, scene serialization and edit-command history.
- Rollback primitives: snapshots and input-timeline foundations for deterministic replay workflows.
- Input runtime: generation-safe device slots, bounded events, action bindings, SOCD resolution and tick-indexed motion recognition.
- Fighting-game simulation: data-driven move windows, hitbox/hurtbox/pushbox separation, clash/trade resolution, guard, hitstop, stun, cancel classes and event receipts.
- Utility AI, particles and camera rigs built from bounded runtime primitives.

## Engine integration model

```text
Game-owned content and rules → Reaper gameplay policy and integration contracts → HopeYouRise C17 runtime → deterministic simulation and CPU reference rendering → host-provided window, input, clock and device services.
```

## Quick start

The standalone engine requires CMake 3.16+ and a C17-capable compiler. The editor requires .NET 10 and a compatible Avalonia environment. Optional Zig conformance uses Zig 0.17.1. Reaper CLI/runtime is required for the integration contract suite.

## Native runtime build

Build and test the standalone runtime:

```bash
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Desktop editor

Build and run the desktop editor:

```bash
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

The platform-specific hyr_editor_bridge library must be available in the editor output's native directory, or selected through the HYR_NATIVE_LIBRARY environment variable.

## Reaper conformance

```bash
reaper integrations/reaper/tests/portfolio_conformance.rpr
```

Optional Zig 0.17.1 numeric/geometry conformance:

```bash
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

## Scope and maturity

The current runtime does not claim a complete hardware GPU renderer, a universal 3D scene editor, arbitrary-shape continuous collision detection, joints, production navigation, a complete asset cooker or streaming service, authenticated online transport, matchmaking or a production rollback coordinator. The 2.5D and 3D paths are staged capabilities: CPU algorithms and descriptors are not a qualified hardware graphics backend.

## Architecture ownership

HopeYouRise owns bounded world state, entity lifecycle, fixed ticks, CPU reference rendering and engine-facing runtime primitives. Reaper owns game-domain policy, deterministic rules, asset/build manifests and conformance orchestration. The host supplies clock, input, session, window, surface and device services. Consuming games own their gameplay content and balance; they remain separate applications.

## Documentation

- [Engine architecture and staged roadmap](docs/)
- [Editor project](src/editor/HyrEditor/HyrEditor.csproj)
- [Editor guide](src/editor/HyrEditor/README.md)
- [Reaper integration contracts](src/integrations/reaper/)
- [Source provenance](src/provenance/SOURCES.md)
- [License](LICENSE)

## Contributing and license

Contributions should preserve the separation between engine runtime, Reaper-owned game policy, host services and consuming-game content. See [LICENSE](LICENSE) and the provenance records in [provenance/SOURCES.md](src/provenance/SOURCES.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). HopeYouRise is the reusable engine. Games that consume it remain separate projects.</sub>

## Visual identity and evidence

The cover is an editorial brand asset, not an engine screenshot. Architecture diagrams explain runtime boundaries and are not proof that a game build is running. A genuine capture must identify the engine commit, consuming-game commit, host platform, renderer, content fixture and execution mode. The editor, reference renderer and standalone runtime have separate maturity and verification states; evidence for one does not certify the others.

---

> 厚积其基，方成其势。
