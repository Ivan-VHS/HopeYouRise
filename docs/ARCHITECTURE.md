# HYR engine architecture

## Product boundary

HopeYouRise is the engine project. HYR is its reusable C17 runtime. Games built with HYR remain separate products and own their domain state, authored content and balance. The engine must not absorb a consuming game's roster, moves, campaign, level definitions or competitive rules.

The architecture is one shared deterministic runtime with selectable 2D, 2.5D and 3D capabilities. These are profiles over shared world, entity, input, timing and presentation contracts, not three unrelated engines.

## Runtime layers

1. **Platform and host boundary.** A host supplies monotonic time, ordered input, caller-owned surfaces, file/resource access, worker scheduling and device providers. HYR consumes explicit callbacks and does not discover devices or obtain operating-system privileges.
2. **Core world.** Fixed-capacity caller-owned state, generation-qualified entity handles, transforms, scene hierarchy, typed component data, event queues, fixed-point arithmetic and canonical serialization.
3. **Simulation and collision.** Authoritative fixed ticks, motion integration, broad-phase candidate queries, narrow-phase geometry and bounded contact response. Game-specific damage and combat adjudication stay in the consuming game or its policy layer.
4. **Rendering.** A renderer-neutral draw-command model feeds the CPU reference renderer and future qualified backends. The shared runtime must not fork transform, clipping or sort semantics per renderer.
5. **Camera, animation and presentation.** Orthographic and perspective camera profiles, sprite clips, animation events, visual interpolation, overlays and presentation-only effects.
6. **Tools, replay and networking contracts.** Scene inspection/edit commands, save envelopes, rollback snapshots, ordered input timelines, headless tests, profiling and host-facing network contracts.

The simulation can run headlessly. Rendering frequency, interpolation, camera effects and visual polish must not advance or mutate authoritative simulation state.

## Spatial profiles

### 2D

- Gameplay coordinates and collision are authoritative in the XY plane.
- Orthographic cameras are the default.
- Z is a presentation layer/depth value unless a game explicitly defines another contract.
- The CPU renderer is the reference path for deterministic sprite ordering, clipping, sampling and blending.

### 2.5D

- Gameplay may remain constrained to a deterministic 2D plane.
- A perspective camera, depth layers, parallax and 3D scenery provide visual depth.
- Collision and gameplay rules remain defined by the selected simulation profile; perspective projection does not silently change hit geometry.
- The current technique catalog includes bounded CPU methods such as grid ray casting, BSP ordering, visibility bitsets and span/tile helpers. These are not a production 3D GPU pipeline.

### 3D

- Full 3D transforms, AABB bounds, camera/projection math, spatial queries and 3D presentation can share the common world identity and fixed-tick model.
- A 3D AABB query/contact primitive is not a full rigid-body solver.
- A CPU raster/presentation helper is not evidence of Vulkan, Direct3D 12, Metal or WebGPU support.
- General 3D physics, navigation, material/shader pipelines and production GPU presentation remain staged work.

## Authoritative flow

~~~text
host clock + normalized input
            |
            v
bounded ordered input batch
            |
            v
fixed simulation tick
            |
            v
world/entity update and collision evidence
            |
            v
game-owned rules and deterministic policy
            |
            v
render snapshot / draw-command list
            |
            v
CPU reference renderer or qualified host backend
~~~

A game chooses one world authority per session:

- **HYR-owned world:** HYR is the only mutable world for that session.
- **External-world presentation:** the game owns simulation and provides HYR a generation-bound read-only snapshot.

Never maintain two mutable ECS/worlds as competing authorities for one match.

## Ownership table

| Concern | Owner |
|---|---|
| Entity/world storage, fixed clock, shared draw-list generation, CPU reference rendering | HYR |
| Gameplay policy, deterministic command admission, replay schemas and game-domain contracts | Reaper |
| Clock/input/session/window/surface/device providers | Duck host integration |
| Match state, roster, content, campaign and balance | Consuming game |
| Creative audio, DSP, sample processing and audio assets | VentuSample or separately qualified provider |

Audio is intentionally not a HYR runtime subsystem. Game events may carry stable cue identifiers, but rendering, DSP, asset decoding and device playback belong outside this repository's runtime.

## Engineering invariants

- Bounded storage and explicit capacity reporting on hot paths.
- Generation checks on entity and resource identities; stale references fail closed.
- Integer fixed-point authoritative state wherever deterministic replay requires it.
- No variable render delta in the authoritative simulation.
- No hidden file, network, process, device or kernel effects.
- Every external action crosses a versioned host contract and is independently authorized.
- Broad-phase collision candidates are diagnostic evidence, not a gameplay verdict.
- A descriptor, schema or roadmap entry is never reported as an implemented provider.
