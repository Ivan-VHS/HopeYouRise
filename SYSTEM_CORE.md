# HopeYouRise — System Core

**Canonical graph:** `.architecture/system-core.v1.json`  
**Schema:** `.architecture/system-core.v1.schema.json`  
**Validation:** `python tools/validate_system_core.py`

This repository is organized as a domain-owned modular monolith. The composition root coordinates the subsystems below; it does not reimplement their algorithms or absorb responsibilities owned by another project.

## Composition root

`composition` is the sole declared composition entrypoint. The manifest also contains all 101 engine-roadmap records, grouped by capability area and linked to their owning core modules. Every subsystem must be reachable through its dependency graph; cyclic dependencies are rejected.

## Owned subsystems

### `world-and-entity`

World lifecycle, entity handles and scene ownership.

Sources: `engine/hyr/src/hyr.c`, `engine/hyr/src/scene.c`, `engine/hyr/include/hyr/hyr.h`

Verification: `integrations/reaper/tests/hope_you_rise_architecture.rpr`
### `simulation-and-collision`

Fixed-step state advancement, collision candidates and physics boundaries.

Sources: `engine/hyr/src/collision.c`, `engine/hyr/src/broadphase.c`, `engine/hyr/src/physics.c`, `engine/hyr/include/hyr/hyr_collision.h`

Verification: `integrations/reaper/tests/hope_you_rise_architecture.rpr`
### `system-graph-and-events`

Ordered subsystem graph and bounded event delivery.

Sources: `engine/hyr/src/hyr_system_graph.c`, `engine/hyr/src/event_bus.c`, `engine/hyr/include/hyr/hyr_system_graph.h`

Verification: `integrations/reaper/tests/hope_you_rise_architecture.rpr`
### `replay-and-presentation`

Replay identity, rollback and renderer adapter contracts.

Sources: `engine/hyr/src/replay.c`, `engine/hyr/src/rollback.c`, `engine/hyr/src/render.c`, `integrations/reaper/games/fighter_core.rpr`

Verification: `integrations/reaper/tests/hope_you_rise_architecture.rpr`

## Lifecycle and evidence

Initial state: `cold`. Readiness is granted only after required dependencies complete their own initialization and verification. The validator checks module identity, dependency closure, cycle freedom, lifecycle references and the existence of every declared source and test file.

## Architecture authority

The system-core graph is the active source of subsystem ownership, dependency order, lifecycle and evidence references. Older numbered catalogues and rule registers are historical input, not independent backlogs or completion scores. A future capability belongs in the owning subsystem with a versioned contract and executable verification; it is not added as another top-level checklist item.

## Boundaries

- The composition root orchestrates owned modules; it does not duplicate their domain algorithms.
- Cross-repository capabilities are consumed through versioned contracts and explicit adapters, never shared mutable state.
- A declared capability is not evidence of execution, hardware access, safety, or production readiness.
