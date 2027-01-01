# HopeYouRise Engine Architecture

**Canonical identity:** reusable game engine (HYR).  
**Runtime anchor:** standalone C17 library in engine/hyr/.  
**Policy language:** Reaper.  
**Host boundary:** Duck / DAK user-space services.  
**Target geometry:** one common architecture with 2D, 2.5D and 3D paths.

## 1. Product boundary

HYR is not a game and does not own a consuming game's roster, characters, moves, arenas, story, progression, assets or balance. Potreby is one independent game consumer. Other games can use the same engine without importing Potreby-specific rules.

The engine must remain independently buildable and usable headlessly. It must not acquire devices, create processes, open files, make network requests or claim operating-system privileges.

## 2. Six cooperating layers

1. **Platform contracts and HAL:** host callbacks for monotonic time, normalized input, surfaces, resource handles, memory and worker scheduling. OS resources remain host-owned.
2. **Core runtime and world data:** fixed-capacity storage, generation-qualified entity handles, transforms, component views, typed event queues, fixed-point math and state serialization.
3. **Simulation and physics:** fixed-step movement, collision candidate generation, bounded contact response, 2D/2.5D/3D geometry and deterministic game-state progression.
4. **Rendering:** shared render-intent/RenderIR model with sprites and tilemaps, depth/parallax for 2.5D, meshes/materials for 3D, visibility, batching, lighting and post-processing contracts.
5. **Camera, animation and presentation:** orthographic, rail/perspective and free-3D camera contracts; sprite and future skeletal animation; HUD/SDF and presentation effects.
6. **Tools, replay and online contracts:** scene/debug inspectors, hitbox/navigation overlays, hot reload, profiling, headless tests, replay and future network adapters.

No audio engine or DSP authoring subsystem is embedded in HYR. Games may emit typed cue intent for an external audio provider. VentuSample owns audio creation, DSP and audio assets. Any playback device service must be a separate host integration and must not mutate authoritative simulation state.

## 3. One simulation authority

A session uses exactly one mutable authoritative world:

- **HYR-owned world mode:** the game advances the HYR world through the C17 runtime.
- **External-world presentation mode:** the game/host owns simulation; HYR consumes a generation-bound read-only snapshot for presentation.

These modes cannot compete inside the same match. A render projection is never a second authoritative ECS.

Simulation advances in integer fixed steps. Render frame cadence, camera shake, interpolation, effects and visual-only AI displays must not change authoritative state. State hashes are deterministic divergence diagnostics, not authentication or anti-cheat proof.

## 4. Coordinate and presentation modes

- **2D:** XY simulation plane and orthographic projection; Z is available for draw ordering.
- **2.5D:** deterministic gameplay may stay on a 2D plane while camera perspective, depth layers, 3D scenery, lighting and shadows provide depth.
- **3D:** full 3D transforms, bounds, spatial queries, navigation, cameras and physically based materials.

All modes use shared identity, resource-generation and frame-admission contracts. A 2D game should not pay for an unused 3D editor or platform provider.

## 5. Current executable foundation

| Capability | Evidence in this repository | Limitation |
|---|---|---|
| World/entity lifecycle | engine/hyr/src/hyr.c | fixed capacity; no general dynamic ECS archetype manager |
| Fixed-step simulation | Q16.16 world accumulator and motion integration | bounded 2D movement foundation |
| Collision | AABB candidate queries, AABB contacts and bounded 2D response | no full 3D rigid-body solver or arbitrary-shape CCD |
| CPU rendering | shared draw list, sprite/texture CPU rendering and 2D/3D CPU primitives | no production GPU provider or swapchain |
| Asset import | bounded BMP decode/import and caller-owned texture registry | no production package cooker or asynchronous stream service |
| Animation | tick-based sprite clip playback | no complete skeletal graph/retargeting runtime |
| Scene tools | serialization and transform command undo/redo model | no full visual editor |
| Replay | snapshot ring and ordered input timeline primitives | no authenticated online rollback service |
| Reaper | policy, camera/projection, pipeline and delivery contracts | policy does not execute GPU or OS effects |
| Pytyliki | native validation and optional physics boundary | provider qualification is separate |
| Host | integration contracts and bridge descriptions | concrete window/input/GPU/session providers remain separate gates |

## 6. Integration rules

- Reaper validates intent and deterministic policy; native owners validate again.
- Host capabilities are granted by the host, never by a Reaper descriptor.
- Render packets are data, not permission to access devices or memory.
- Asset IDs are opaque identities, not file paths, pointers or permissions.
- Hardware evidence is read-only unless a separate approved host transaction exists.
- A missing capability is reported as missing; no inferred provider is advertised as available.
- Every cross-repository adapter has a versioned contract, explicit owner, bounded inputs, failure semantics and fixtures.
- Consuming games own game-domain content and state transitions.

## 7. Audio boundary

Audio generation, sample authoring, DSP and audio assets remain outside the engine and are owned by VentuSample. HYR must not introduce an embedded mixer, codec library, audio device callback or parallel creative audio stack. Game-specific cue IDs can be expressed as metadata and passed across a versioned external boundary.

## 8. Security and provenance

No untrusted game asset or script becomes native code. Package manifests, asset ranges, generations and checksums are validated before admission. Native device access belongs to host/provider layers. Every copied file retains source/license attribution in provenance/.

DAK currently declares no reuse license for its repository source; DIND has no identified repository license. Their source code is not copied into this repository without permission. HYR contains separately authored integration contracts and links to their upstream specifications.
