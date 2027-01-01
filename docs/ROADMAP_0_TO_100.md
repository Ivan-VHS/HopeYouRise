# HYR capability roadmap: 0 → 100

The 0–100 model is a dependency-ordered capability catalog, not a completion percentage. The Reaper source snapshot in integrations/reaper/backend/game_engine_roadmap_100.rpr contains 101 individually identified records. The stages below consolidate that catalog with the user-supplied hybrid 2D / 2.5D / 3D blueprint. Audio-runtime work is intentionally excluded.

| Stage | Scope | Exit evidence |
|---|---|---|
| 0–10 | Build, diagnostics, memory limits, fixed-point math, monotonic clock, headless startup | Reproducible native builds, overflow/capacity tests, deterministic clock fixtures |
| 11–20 | World/entity lifecycle, component storage, scene graph, resource identities, serialization and event queues | Generation/stale-handle tests, scene round trips, schema compatibility tests |
| 21–30 | Keyboard/controller/pointer input, action mapping, input buffering, command sequencing and remapping | Provider conformance, ordered-batch tests, focus-loss/hotplug cases |
| 31–40 | Shared render graph, 2D sprites/tilemaps, 2.5D presentation, 3D CPU/reference path and future GPU provider seam | Golden images, draw-list parity, target frame-time and backend conformance |
| 41–50 | Orthographic/rail/perspective camera rigs, group framing, camera bounds and presentation events | Deterministic camera fixtures, clip prevention and visual regression |
| 51–60 | Broad/narrow phase, AABB/OBB/capsule/sphere geometry, character controllers and contact response | Shape fixtures, tunneling tests, stable contact ordering, cross-target numeric evidence |
| 61–70 | Sprite/skeletal animation, frame events, gameplay state transitions and hitstop presentation | Tick-exact animation transitions, replay parity and bounded authoring data |
| 71–80 | Headless AI, perception, utility scoring, behavior execution and navigation adapters | Seeded AI fixtures, bounded-compute budgets, fairness/readability review |
| 81–90 | UI/HUD, localization, accessibility, particles and effects | Accessibility checks, layout/visual regression, frame-budget evidence |
| 91–100 | Scene/editor tools, asset cooking, replay tooling, online coordinator, packaging and release hardening | End-to-end CI, soak/fuzz tests, reproducible packages and target-specific release evidence |

## Rules for advancing a stage

1. Identify the canonical owner before adding a module.
2. Prefer composition of existing world, scene, animation and render contracts over a second subsystem.
3. Add the smallest real implementation slice; do not create empty placeholder directories.
4. Add positive, negative and boundary tests in the same change.
5. Record actual target/compiler/provider evidence.
6. Keep game-specific rules in the consuming game or Reaper policy layer.
7. Keep creative audio/DSP outside HYR.
8. Treat the roadmap catalog's maturity values as requirements metadata, not proof of native functionality.

## 2D / 2.5D / 3D progression

A shared entity, clock and render-intent model is the stable base. Geometry and camera profiles may differ, but rendering and simulation must remain separated. A 2.5D build may constrain gameplay to XY while using perspective presentation. A 3D build requires real 3D collision, camera, scene, material and provider evidence; adding Z coordinates alone does not qualify it.
