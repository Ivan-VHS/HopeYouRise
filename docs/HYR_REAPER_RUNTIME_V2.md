# HYR Reaper-native runtime v2 integration

**Canonical Reaper source:** `Ivan-VHS/Reaper/games/hope_you_rise/runtime/`  
**Native runtime owner:** HopeYouRise C17  
**Cross-language conformance:** Zig 0.17.1  
**Task:** `2027-01-01-hyr-reaper-runtime-expansion-v2`

## What was added

The Reaper integration now has role-fit modules for eight deterministic domains:

1. `world_runtime.rpr` — world descriptors, generation-qualified handles and command envelopes.
2. `spatial_partition.rpr` — half-open AABB broad phase, negative-coordinate floor mapping and stable candidate ordering.
3. `animation_graph.rpr` — deterministic state transitions and rational-rate clip stepping.
4. `rollback_timeline.rpr` — per-player ordered input, digest-bound snapshot envelopes, late input disposition and bounded resimulation planning.
5. `asset_catalog.rpr` — digest/path admission, dependency DAG and package budget validation.
6. `particle_runtime.rpr` — bounded fixed-step particle emission, deterministic seed progression and lifetime expiry.
7. `frame_graph.rpr` — render-resource declarations, pass dependencies and cycle/hazard rejection.
8. `ai_behavior.rpr` — fixed-integer utility scoring, eligibility and an explicit decision-work budget.

The source snapshots are mirrored under `integrations/reaper/games/hope_you_rise/runtime/`. Reaper is the source-language owner; the mirrored files are integration snapshots, not a second runtime owner.

## Authority and safety

- The C17 HYR world remains the only mutable world authority.
- Reaper validates commands and deterministic policy. The native runtime revalidates commands before mutation.
- Broad-phase overlap is not a confirmed combat hit. Hit receipts must originate from the native physics provider and pass the existing combat receipt contract.
- Animation, particles and AI policy do not write directly into world memory.
- Frame-graph validation does not create GPU devices or submit GPU work. The host provider performs those effects.
- Asset digests are shape-validated here; trusted bytes must still be hashed and verified by the package/build provider.
- Rollback metadata describes replay eligibility; actual snapshots remain native runtime byte payloads.

## Verification

Reaper now has `tests/hope_you_rise_runtime_v2.rpr` and a dedicated workflow that runs the source on both the reference engine and VM. HopeYouRise mirrors the test and modules for integration review. CI results remain pending until GitHub Actions reports success for the exact head SHA.

## Build boundary

The standalone engine remains C17 + optional Zig. Python is not a runtime or packaging dependency of the HopeYouRise archive. The existing Reaper language toolchain currently uses Python to launch its reference interpreter and VM in CI; that is an implementation detail of the Reaper toolchain and is not copied into the HYR release bundle.
