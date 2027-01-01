# Original game-engine roadmap workbooks

Two source workbooks are preserved as binary files in this directory. They are archival source artifacts, not regenerated summaries.

## Files

- `Game_Engine_Roadmap_0_to_100.xlsx` — the original engine roadmap. Its main roadmap tab contains the sequence ENG-000 through ENG-100 (101 stage records), with category, technology/API, dependencies, output artifact, target budget, priority, declared status and detailed Definition of Done. The workbook also includes Reaper implementation mapping.
- `Reaper_Game_Engine_Roadmap_0_to_100.xlsx` — the complementary Reaper implementation/ownership workbook, mapping engine stages to Reaper modules, contract maturity, owner, dependency and next implementation action.

## How to read the status fields

The source spreadsheets preserve their original values and formatting. A source cell labelled "Готово" or "В работе" is historical planning metadata; it is not proof that the corresponding runtime/provider/test exists in this repository today. Current implementation maturity is defined by [IMPLEMENTATION_STATUS.md](../../docs/IMPLEMENTATION_STATUS.md) and actual CI/test evidence.

## Consolidated architecture

The current canonical dependency graph is [System Core](../../.architecture/system-core.v1.json), with its human overview in [SYSTEM_CORE.md](../../SYSTEM_CORE.md). All 101 engine stages have been migrated into ten capability-area requirement groups attached to the owned engine modules. The workbooks remain archival source artifacts; they do not override module ownership or current maturity/evidence in System Core.

The source sequence is grouped into:

1. Core/build, diagnostics, memory and resource foundations.
2. Platform clock, window and input acquisition; action mapping, motion recognition and input buffering.
3. Math, deterministic PRNG, ECS, hierarchy, event bus and state machines.
4. Rendering initialization, GPU resources, 2D sprites, 3D/PBR, cameras, lighting and post-processing.
5. Deterministic physics, broad/narrow collision, pushbox/hurtbox/hitbox, clash/trade, corner behavior, projectiles and bounce rules.
6. Character motion, frame data, animation, combat state transitions and presentation.
7. Audio, asset/resource streaming, serialization and UI.
8. Network transport, state snapshots, rollback, input delay, lobby/matchmaking, replay, scripting and AI.
9. Profiling, cache/layout optimization, culling, capture analysis, soak tests, CI/release and final documentation.

HYR currently implements only the bounded slices documented in [IMPLEMENTATION_STATUS.md](../../docs/IMPLEMENTATION_STATUS.md). In particular, the roadmap's production GPU pipeline, general rigid-body physics, full editor/content pipeline and online coordinator remain staged work. The audio rows are retained in the source workbook for provenance but audio runtime ownership remains with VentuSample and is excluded from HYR.

## Profile choices are not universal constants

The source materials mention both 60 Hz and 120 Hz fixed-step profiles, and more than one input-buffer depth. Those values must remain explicit per game/runtime profile. They must not be silently collapsed into one hard-coded engine-wide rule.
