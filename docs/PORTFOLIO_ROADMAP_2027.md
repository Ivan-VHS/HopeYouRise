# HopeYouRise — Portfolio Roadmap 2027

**Task:** 2027-01-01-portfolio-roadmap-auto-realization
**Role:** Reusable standalone C17 game engine (HYR), not a game application.

## Baseline
HopeYouRise owns bounded world state, generation-safe entities, fixed-step simulation, CPU reference rendering, collision primitives, animation/scenes, input runtime and replay foundations. Games own their characters, rules, levels, authored assets and balance. Host providers own window, clock, input and devices. Hardware GPU, production 3D and online-service capability must not be inferred from reference primitives.

## Stages
1. **P0 — Runtime invariants.** Inventory world/entity lifecycle, allocator bounds, fixed tick, serialization and state hashing. Gate: lifecycle, overflow, stale-handle and deterministic hash tests.
2. **P1 — Simulation/physics.** Improve collision, spatial queries, contact events and fixed-point behavior within declared 2D/3D scope. Gate: property, boundary and deterministic replay tests.
3. **P2 — Renderer and assets.** Harden CPU reference renderer, texture loading, frame output and asset manifests; define hardware-backend interface separately. Gate: pixel goldens and bounded malformed-asset tests.
4. **P3 — Animation/input/scenes.** Integrate tick-based animation, device-independent input mapping, scene serialization and edit history. Gate: deterministic timeline and migration fixtures.
5. **P4 — Replay and rollback.** Complete bounded replay envelope, checkpoints, revision compatibility and rollback coordinator prerequisites. Gate: corruption, sequence, divergence and cross-build tests.
6. **P5 — Engine integrations.** Qualify Reaper policy/conformance and consumer adapters for Potreby without importing game-specific content into the engine. Gate: consumer tests and ownership checks.
7. **P6 — Platform qualification.** Profile native builds and declare host/GPU/backend support only after real target execution. Gate: per-platform evidence and reproducible build receipt.

## First slice
Run CMake/CTest and Reaper conformance; inspect the current replay and Zig build lanes; close the first failing or missing integration test before expanding rendering scope.

## Cross-repository boundaries
Reaper owns gameplay policy and conformance. DAK owns OS/session/window/device services. Potreby owns its game content and balance. VentuSample owns audio runtime/output. Noi reviews captured media.

## Completion
HYR remains reusable and game-agnostic. CPU reference rendering, descriptor catalogues and host tests are not production hardware-renderer or platform certification.