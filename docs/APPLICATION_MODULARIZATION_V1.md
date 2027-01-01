# HopeYouRise — Application Modularization v1

**Product boundary:** reusable standalone C17 game engine  
**Portfolio task:** `2027-01-01-application-modularization`  
**Status:** canonical target map created; source migration is not yet claimed complete.

## Product identity

HopeYouRise (HYR) remains a reusable game engine, not a game application. The engine exposes one coherent, documented C17 product surface. Games such as Potreby remain separate consumers and retain ownership of game rules, content, fighters, levels, campaigns, balance and game-specific progression.

## Canonical module ownership

| Module | Responsibility | Owns | Contract |
|---|---|---|---|
| `core-world` | Own bounded caller-visible world state, generation-qualified entities, deterministic fixed-step simulation and stable state hashing. | world storage, entity identity, simulation tick, state hash | C17 world/entity API |
| `rendering` | Own CPU reference rendering, draw command generation, texture/resource registration and portable raster algorithms. | draw commands, ARGB framebuffer, texture registry, renderer resource limits | renderer API |
| `collision-physics` | Own bounded 2D/3D AABB collision queries and contact response primitives without owning game-specific damage/rules. | collision primitives, contact queries, spatial response | collision API |
| `animation-scenes` | Own tick-based sprite animation, scene serialization, edit-command history and scene lifecycle primitives. | animation clocks, scene format, edit command history | scene/animation API |
| `input-actions` | Own device slots, bounded input events, action bindings, SOCD resolution and tick-indexed motion recognition. | device slots, input queue, action maps, motion state | input API |
| `rollback-replay` | Own snapshots, input timelines, deterministic replay envelope and checkpoint validation as reusable engine primitives. | snapshot format, input timeline, replay records, checkpoint ordering | replay and rollback API |
| `engine-host-bridge` | Define narrow host-provided window, input, clock, audio endpoint and file service contracts; never own OS permissions/drivers. | host service vtable, lifecycle bridge, capability declarations | engine host bridge contract |
| `editor-tooling` | Present engine inspection and project workflows using the same runtime APIs without creating a second simulation authority. | editor project state, debug inspector, tool command routing | editor/tool integration API |

Implementation roots currently identified: `engine/hyr/`, `docs/`, `tests/`, `build.zig/`. Machine-readable module ownership is in `config/application-modules.v1.json`.

## Canonical data and compatibility

- Versioned C API/ABI, world/entity, renderer, collision, animation, input, rollback, replay and host bridge contracts remain canonical in engine/hyr/include and documented schemas.
- Engine runtime state, entities, deterministic world data, renderer resources, input events and replay/checkpoint payloads remain owned by their respective engine modules; game-specific fighters, levels, rules and campaigns remain in consuming games such as Potreby.
- Engine/editor preferences, debug settings and project-specific engine configuration remain separate from deterministic simulation state and game-owned content.
- Scene documents, editor project state, asset references, replay files, checkpoints, debug sessions and engine project history remain stable, versioned and recoverable.
- Engine build revision, ABI version, compiler/toolchain, target profile, deterministic settings, asset hashes and replay compatibility receipts remain attached to engine artifacts.
- Existing exported C symbols, header names, ABI layouts, serialized scene/replay formats and integration contracts are preserved until a versioned transition and consumer migration are verified.
- Old source paths, API names and build targets are not guessed during initial inventory. Exact aliases will be introduced only after inspecting the real source and external callers.
- Any compatibility alias must delegate to the canonical engine module and must not retain a second simulation, renderer, input queue or replay state store.

## Migration and cleanup

1. Inventory public headers/symbols, internal call graphs, build targets, game consumers, serialized formats and host integration points.
2. Consolidate repeated engine responsibilities behind canonical C17 module APIs with documented ownership and bounded behavior.
3. Add temporary C/API/build compatibility facades for discovered legacy entry points and migrate consumers incrementally.
4. Verify deterministic parity, ABI layout, replay/scene serialization, normal/boundary/failure cases, restart and recovery behavior.
5. Remove superseded code only after no consumer remains, all relevant CMake/Zig and consumer tests pass, and rollback is proven.

Do not delete game-owned data, project/scene history, asset references, user settings or supported engine features. The final cleanup removes obsolete duplicate engine implementations, not user or game content. See the [portfolio modularization standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/APPLICATION_MODULARIZATION_PORTFOLIO_STANDARD_V1.md) and [manifest schema](https://github.com/Ivan-VHS/Reaper/blob/main/schemas/application-modules.v1.schema.json).

## Existing local task-path compatibility

This repository's current local portfolio workflow still consumes `config/.portfolio/task.json`. It is retained as a temporary compatibility mirror of the canonical root `.portfolio/task.json`; its pre-migration content is archived under `config/.portfolio/history/`. Remove this path only after the workflow and all callers migrate and CI verifies the root path exclusively.
