# Visual Pipeline Adoption — HopeYouRise

**Role:** reusable game-engine rendering contracts and deterministic reference implementation.

## Adopted work

- Extend the renderer-neutral API with versioned material parameters, scene lights, camera state, color-space metadata, quality tiers and post-process intent.
- Keep the CPU reference renderer deterministic and usable in headless tests; advanced backends implement the same contract with explicit capability negotiation.
- Add bounded 2D/3D resource registries, stable asset IDs, resource lifetime checks, draw/instance batching and explicit fallback behavior.
- Separate game-authored data from engine-owned algorithms. Potreby may consume engine contracts but fighter rosters, frame data, stage art, combat rules and game identity remain in Potreby.
- Define optional interfaces for GPU particles, shadows, reflections, temporal upscaling, VR/AR and compute without making those features required by the portable C17 core.
- Add capture/replay evidence for render command streams and fixed-seed visual test scenes.

## Acceptance gates

1. Existing deterministic simulation and CPU renderer behavior remain backward-compatible.
2. New API records are versioned and bounded; invalid resources fail closed.
3. Every optional backend feature has a capability bit, fallback and test.
4. Renderer tests run headlessly and do not require a window system or physical GPU.
5. Engine contracts do not embed a consuming game's assets, lore or balance.
