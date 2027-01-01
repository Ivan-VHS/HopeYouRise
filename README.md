# HopeYouRise (HYR)

**HopeYouRise is a general-purpose game engine.** It is not a standalone game. Games built with HYR own their own characters, levels, combat rules, campaigns, authored assets and balance.

HYR is designed as one reusable engine architecture for **2D, 2.5D and 3D**. The same world/runtime contracts serve different projection, camera, physics and rendering paths.

## What is consolidated here

This repository brings the engine runtime and its game-engine ecosystem work into one home:

- Native C17 runtime: bounded world storage, generation-safe entities, Q16.16 fixed-step simulation and canonical state digest.
- CPU/reference rendering: shared render commands, textured and solid sprites, clipping, alpha composition and additional 2D/3D CPU rendering algorithms.
- Physics foundations: 2D AABB contact response and 3D AABB contact/query helpers; not a full general-purpose 3D solver.
- Animation and authoring foundations: tick-based sprite animation, scene serialization, transform command history and rollback/input timeline primitives.
- Reaper integration: scene/math/projection, RenderIR, asset/pipeline metadata, gameplay policy and deterministic contracts.
- Pytyliki integration: separate native validation and optional low-level physics/provider boundaries.
- OPlague integration: read-only device/GPU evidence for diagnostics and target qualification.
- Separate game consumers and reference work: Potreby remains under games/potreby/, outside the engine core.
- Engineering integrations for numerical conformance, visual review, motion authoring, build evidence and audio handoff.

## Current executable baseline

The native C17 target under engine/hyr/ includes:

- fixed-capacity world/entity storage and generation-qualified handles;
- Q16.16 deterministic fixed-step motion and bounded catch-up;
- AABB candidate queries and a bounded sequential 2D AABB contact solver;
- generation-checked texture registry and bounded BMP import;
- a shared renderer-neutral draw list and CPU reference renderer;
- 2D/3D CPU rendering primitives and a bounded catalogue of rendering techniques;
- tick-based sprite animation, scene serialization/editor command history and snapshot/input rollback primitives.

These are implemented foundations, not feature-parity claims for the full 0→100 engine blueprint.

## Explicitly not claimed

- Production Vulkan, Direct3D 12, Metal or WebGPU rendering, swapchains or shader compilation.
- Complete 3D rigid-body physics, arbitrary-shape CCD, joints, constraints or production navigation.
- A complete 3D skeletal animation graph or authoring editor.
- A production asset cooker, general asynchronous streaming service or mod runtime.
- Authenticated online transport, matchmaking, server authority or production rollback networking.
- Operating-system privileges, kernel modules, device polling or process launching.

A descriptor, plan, policy module or integration seam is not evidence of a working native provider.

## Build and test

Requirements: CMake 3.16+ and a C17 compiler.

~~~sh
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Sanitizer build:

~~~sh
cmake -S . -B build-asan -DHYR_ENABLE_TESTS=ON -DHYR_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan --parallel
ctest --test-dir build-asan --output-on-failure
~~~

## Ownership boundaries

| Concern | Owner |
|---|---|
| World state, entity lifecycle, fixed ticks, engine collision and CPU rendering | HYR |
| Game rules, action admission, deterministic policy and scripting contracts | Reaper |
| Host clock/input/session/window/surface/device services | Duck / DAK integration |
| Low-level native validation and qualified hardware mechanisms | Pytyliki |
| GPU/device evidence and diagnostics | OPlague |
| Game characters, levels, match rules, campaign and assets | Each consuming game |
| Audio creation, DSP authoring and audio assets | VentuSample |

HYR does not embed a second audio engine or DSP workstation. Audio is an external, versioned game/host integration concern; VentuSample is the specialist audio owner.

## Repository guide

- engine/hyr/ — the standalone C17 engine runtime and tests.
- integrations/reaper/ — Reaper contracts and policy sources.
- integrations/pytyliki/ — native validation and optional physics boundary.
- integrations/oplague/ — read-only hardware evidence integration.
- games/ — separate game consumers and samples.
- docs/ — architecture, roadmap, research and maturity notes.
- provenance/ — source revisions, licensing and transfer records.
- tools/ — repository validators and integration utilities.

## Provenance

Imported code retains its originating repository's license and source attribution. See provenance/SOURCES.md and provenance/manifest.v1.json. DAK and DIND source files are not copied where reuse permission is absent or unclear; their integration points are represented by separately authored contracts and references.

## Project rule

A capability is marked implemented only when owning code, contract, failure behavior, tests and target evidence agree. See docs/ARCHITECTURE.md and docs/ROADMAP.md.
