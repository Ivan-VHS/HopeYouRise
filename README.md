# HopeYouRise Engine (HYR)

**HopeYouRise** is a reusable game-engine project. **HYR** is its standalone, bounded C17 runtime. It is not a game-specific product build: consuming games own their characters, rules, levels, assets, campaigns and balance.

This repository consolidates the HYR runtime work, Reaper game-policy contracts, the 2D / 2.5D / 3D engine blueprint, deterministic simulation and fighting-game research, plus documented host-integration boundaries.

## Current implementation

The initial import includes the current non-audio HYR C17 implementation and focused native tests:

- caller-owned world storage, generation-qualified entities and bounded Q16.16 fixed-step simulation;
- deterministic state hashing, stable draw-command generation and a CPU ARGB8888 reference renderer;
- texture registration and bounded BMP import;
- 2D AABB contact response and 3D AABB contact/query foundations;
- native CPU 2D/3D rendering utilities and a bounded catalog of 35 graphics techniques;
- tick-based sprite animation, scene serialization/edit-command history, and snapshot/input-timeline rollback primitives.

These are runtime foundations, not a claim that every feature in the full 0–100 blueprint is finished.

## Explicitly not claimed

- No production Vulkan, Direct3D 12, Metal or WebGPU renderer, swapchain or shader compiler.
- No complete 3D rigid-body physics system, arbitrary-shape CCD, joints or production navigation.
- No complete content cooker, general asset streaming service, full scene editor or game-authoring IDE.
- No authenticated online transport, matchmaking service or production rollback coordinator.
- No operating-system privileges, kernel module, built-in device polling or process launcher.

The 2.5D / 3D paths are staged capabilities. CPU algorithms and descriptors must not be confused with a qualified hardware backend.

## Ownership boundaries

| Layer | Owner | Responsibility |
|---|---|---|
| World, entity lifecycle, fixed ticks, CPU reference rendering | HYR | Standalone C17 runtime |
| Game-domain rules, deterministic policy, command and replay contracts | Reaper | .rpr policy modules and validation |
| Clock/input/session/window/surface/device providers | Duck host integration | Explicit user-space adapters |
| Roster, levels, combat rules, authored assets and balance | Consuming game | Authoritative application state |
| Creative audio, DSP and audio assets | VentuSample or a separately qualified provider | Outside the HYR runtime |

One mutable simulation world must have exactly one authority. A game may use HYR as its world runtime, or consume a read-only HYR presentation projection; those modes must not compete.

## Build and test

~~~sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

The standalone native target has no mandatory third-party dependencies. Optional platform integrations must be enabled only after their providers and dependencies are qualified.

## Repository guide

- engine/hyr/ — standalone C17 runtime, public headers, and native tests.
- integrations/reaper/ — Reaper-owned contracts and policy source snapshots; run them with the matching Reaper toolchain.
- docs/ — architecture, maturity, staged roadmap, gameplay profiles, verification and integration boundaries.
- provenance/ — upstream paths, revisions, license and transfer notes.

## License and provenance

The imported HYR/Reaper source is redistributed under Apache-2.0; see LICENSE. Upstream origin and file-level provenance are recorded in provenance/SOURCES.md. External host code with a different reuse status is linked, not silently copied.

## Project rule

A capability is **implemented** only when its owning code, contract, failure behavior, tests and target evidence agree. A roadmap row, descriptor, reference policy or open integration is not proof of a working native provider.

## Complete portfolio archive

The unified source package preserves the HopeYouRise engine alongside current GitHub source snapshots for Duck, Reaper, Pytyliki, OPlague, VentuSample, Kaskad, SAM, Kungen, Potreby, DIND, Noi and Builder-UPT. It also includes a catalog of the development directions recorded in the available chat context.

- [Archive assembly and rebuild instructions](docs/PORTFOLIO_ARCHIVE.md)
- [Chat development catalog](docs/CHAT_DEVELOPMENT_CATALOG.md)
- [Source repository registry](provenance/source-repositories.v1.json)

The GitHub Actions workflow named Build HopeYouRise portfolio archive validates the 13-repository work order, builds the ZIP and uploads it with SHA-256 integrity data as the HopeYouRise-Portfolio artifact.
