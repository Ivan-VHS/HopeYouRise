# HopeYouRise Visual Authoring & Motion Studio v1

**Status:** engineering target and implementation contract. Planned systems are not represented as already implemented.

## 1. Product target

HopeYouRise Studio is to become one native desktop environment for creating, editing, previewing and rendering:

- 2D games, sprite animation, 2D rigs and motion graphics;
- 2.5D scenes with depth, parallax, perspective cameras and 3D set dressing;
- full 3D scenes, materials, lighting, physics and skeletal animation;
- mixed 2D/3D compositions, camera moves, titles, effects and shot sequences.

This is more than a 3D viewport. The complete workflow is: import or create assets, build a scene, animate properties, preview at deterministic time, inspect performance, render frames and package the result.

HopeYouRise remains a reusable, game-agnostic engine. A consuming game owns its characters, rules, levels, campaign and balance. HYR owns reusable scene, graphics, animation, physics and editor systems.

## 2. Verified starting point

| Area | Existing source | Current boundary |
|---|---|---|
| Simulation and world | src/engine/hyr/src/hyr.c | Bounded C17 world, generation-qualified entities and fixed-step Q16.16 simulation |
| CPU 2D/3D graphics | src/engine/hyr/src/render_plus.c | CPU routines for 2D composition and 3D transforms, frustum/clipping, raster/depth, GGX lighting and tone mapping; not a GPU device backend |
| Sprite animation | src/engine/hyr/src/animation.c and hyr_animation.h | Tick-driven frame clips and frame events; not transform tracks, 2D rigging or skeletal animation |
| 3D physics | src/engine/hyr/src/physics3d_jolt.cpp and hyr_physics3d.h | Optional Jolt 5.6.0 C-ABI adapter: static/kinematic/dynamic bodies, box/sphere/capsule/convex-hull shapes, fixed/hinge constraints, raycast and linear-cast CCD for dynamic bodies |
| Physics build gate | src/engine/hyr/CMakeLists.txt | Jolt is opt-in via HYR_ENABLE_JOLT_PHYSICS; enabling it fetches Jolt and adds a C++17 implementation |
| Scene/editor bridge | src/engine/hyr/src/editor_bridge.c | Versioned bounded native editor ABI |
| Desktop editor | src/editor/HyrEditor/ | C# / Avalonia shell with 2D sprite viewport, hierarchy, transform inspector, undo/redo, play/pause and scene save/load |
| Asset package | src/engine/hyr/src/pack.c | Existing HYRPAK1 package path; extend it instead of creating a competing package format |
| Camera/particles | hyr_camera_rig.c and hyr_particles.c | Runtime helpers; not a complete 3D camera/editor or visual effects authoring suite |

The next work must extend the C17 runtime and editor bridge rather than replace them with a second engine.

## 3. Ownership and invariants

1. **C17 remains the authoritative reusable runtime.** Simulation, scene state, animation evaluation and engine-facing resource identities live behind public C APIs.
2. **C# / Avalonia remains the editor host.** It owns windows, file dialogs, docking, input focus, viewport presentation, timeline interaction and local document UX. It must not create a competing simulation world.
3. **Reaper owns authoring policy and workflow.** It may validate typed project/scene commands, deterministic rules, build manifests and production recipes. It does not become a second renderer or native world.
4. **Duck owns host services.** Clock, input, session, window/surface and device access are explicit host capabilities. HopeYouRise remains a user-space engine.
5. **A consuming game owns its domain truth.** Game-specific combat, campaign, story, roster, character stats and balance do not move into the reusable editor.
6. **No audio engine is added to HYR.** The engine can publish semantic cue IDs and timeline markers; VentuSample owns sample assets, DSP, mixing and audio rendering.

Every public boundary needs a version, structure size, capacity rules, ownership/lifetime rules, error model and compatibility policy. Resource handles must be generation-qualified. File paths, device handles and raw OS pointers must not leak into serialized scenes.

## 4. Shared runtime architecture

### 4.1 Scene and transform graph

Move beyond a flat sprite list to a versioned scene document containing stable entity IDs and parent-child relationships. Each node may carry typed components:

- transform and visibility;
- sprite, tilemap, vector shape or text;
- mesh, material and skin;
- camera and light;
- animation player, animation graph and constraint;
- particle emitter and render effect;
- physics body and joint reference;
- game-owned opaque component payloads.

The scene graph must validate missing parents, cycles, duplicate IDs, invalid component versions and excessive depth before accepting a document. Parent changes are transactional. Transform evaluation computes local and world matrices with dirty-subtree propagation; it must not recompute every node after every inspector edit.

The 2D path uses XY transforms and explicit draw order. The 2.5D path adds depth and camera projection without forcing gameplay onto a 3D physics world. The 3D path uses translation, quaternion rotation and scale, with explicit local/world transform display.

### 4.2 Time model

Use integer engine ticks as canonical time for simulation and deterministic animation. Store frame rate as a rational numerator/denominator, not floating-point FPS. Store subframe positions as bounded integer fractions. Convert to wall-clock time only at the editor/export boundary.

Separate two evaluation lanes:

- **Deterministic lane:** gameplay animation, state transitions, collision-relevant motion and replayable events. Fixed-tick evaluation, stable ordering and deterministic numeric rules are mandatory.
- **Presentation lane:** cinematic curves, camera shake, visual-only effects and editor preview. It may use higher precision, but may never mutate authoritative game state.

Scrubbing is read-only by default. Event delivery while scrubbing is disabled unless the user explicitly selects event-preview mode. A loop boundary, reverse playback, dropped frame or seek must not silently duplicate gameplay events.

### 4.3 Typed animation tracks

A track targets a stable component/property identifier, not a mutable display name. A key contains time, typed value, interpolation mode and optional tangents. Required interpolation modes:

- Step for discrete states and visibility;
- Linear for predictable transitions;
- Hermite for velocity-aware curves;
- cubic Bezier for motion-design easing;
- quaternion-aware interpolation for 3D rotations.

Add explicit pre/post extrapolation, clip duration, loop mode, event markers, layer masks, blend weight and evaluation priority. Reject overlapping writes to the same property unless the track declares a blend/composition rule.

Project and clip files need schema versions, bounds for track/key/event counts, stable IDs and migration paths. Never serialize runtime pointers.

## 5. 2D, 2.5D and 3D creation paths

### 5.1 2D production

The 2D authoring path should include:

- sprite sheets, atlases, flipbooks and per-frame metadata;
- pivot/anchor editing, nine-slice regions and pixel-grid snapping;
- transform, color, opacity, UV, layer and visibility tracks;
- tilemap layers, chunk-based rendering and collision overlays;
- 2D skeletal rigs with bones, weighted vertices, IK and deformation meshes;
- shape paths, masks, clipping, blend modes, gradients and vector outlines;
- text layers using SDF/MSDF assets, paragraph layout and animated properties;
- onion skin, ghost frames, frame tags, contact sheets and event markers.

Keep the existing HyrAnimClip playback compatible. The typed-track system must compose with it rather than break existing sprite clips.

### 5.2 2.5D production

2.5D is a first-class scene mode, not a hack. It should support 2D gameplay planes with 3D set dressing, depth layers, parallax, orthographic or perspective cameras, depth-aware particles, light/shadow interaction and camera rails.

A scene declares which entities participate in gameplay simulation and which are presentation-only. Depth sorting must be stable. Visual depth must not change collision semantics unless the scene explicitly opts into 3D gameplay.

### 5.3 Full 3D production

The 3D scene path should deliver:

- scene hierarchy, local/world transforms, selection, gizmos and snapping;
- mesh import, normals/tangents, UV sets, skin weights and morph targets;
- PBR materials: base color, metallic, roughness, normal, occlusion and emission;
- directional, point and spot lights, environment lighting and shadow maps;
- perspective/orthographic cameras, frustum culling and camera rigs;
- skeleton inspection, animation previews and physics debug overlays;
- collision layers, body constraints, raycasts and character-controller workflows;
- GPU instancing, LOD, visibility culling and frame profiling once a hardware provider is qualified.

Use glTF 2.0 / GLB as the primary interchange target for meshes, node transforms, skins and morph-target animation. The engine must define its own runtime playback, state-machine and property-binding behavior; the interchange format alone does not provide those policies. Import validation must check buffer sizes, accessor ranges, path traversal, hierarchy cycles, joint references, animation counts and texture limits before asset admission.

## 6. Animation and motion system

### 6.1 Runtime animation

Grow the runtime in layers:

1. Sprite-frame clips and event markers; preserve the current API.
2. Transform/property clips for 2D and 3D entities.
3. 2D rig animation and mesh deformation.
4. 3D skeletons, inverse-bind matrices, skinning and morph targets.
5. Animation state machines, 1D/2D blend spaces, additive layers, masks and transition rules.
6. Root-motion extraction, animation retargeting, IK (CCD/FABRIK), look-at and two-bone constraints.
7. Deterministic animation-event dispatch and replay fixtures.

Importers should preserve source timing and animation names but normalize to HYR's versioned clip model. glTF animation channels are input data, not an engine state machine.

### 6.2 Motion Studio timeline

The editor should provide a multi-track sequencer with:

- clip lanes, property tracks, event/marker tracks and nested compositions;
- Dope Sheet for keyframe timing and Graph Editor for curve/tangent shaping;
- snapping to frames, ticks, markers, cue markers and clip boundaries;
- range selection, ripple edits, trim, slip, split, duplicate and grouped operations;
- editable easing presets plus direct Bezier handles;
- camera, light, material, text, shape, particle and transform animation;
- path animation, follow/path constraints and camera rails;
- play, pause, frame-step, loop range, scrub and deterministic preview;
- auto-key with clear armed-property state and a full undo transaction;
- clip retiming, speed curves, nested compositions and render ranges.

A timeline operation is a document transaction. Undo/redo must restore the whole edit, not only the last numeric field. The editor should show whether a track is gameplay-deterministic or presentation-only.

### 6.3 2D/3D motion graphics

Support 2D vector shapes and text in the same timeline as 3D cameras, meshes and lights. Add masks, parent constraints, path-follow, procedural modifiers, particle emission and compositing as versioned effects. Effects must be deterministic when used in the deterministic lane and explicitly labelled non-deterministic when presentation-only.

Export first to numbered image sequences and a versioned render manifest. Video encoding can be supplied by an external, locally configured provider. Do not add a second audio mixer to HYR.

## 7. Rendering architecture

The current CPU algorithms remain the correctness/reference path. They are useful for tests, headless rendering and fallback, but they are not a production GPU backend.

Add a renderer-neutral provider ABI with:

- capability query and explicit backend/version identification;
- device, surface and swapchain lifecycle;
- generation-qualified buffers, images, views, samplers and pipelines;
- command submission, fences, frame-in-flight limits and resize handling;
- shader compilation/reflection and pipeline cache;
- device-loss detection and deterministic resource recovery;
- debug labels, timestamps, GPU memory accounting and capture hooks.

Qualify one real hardware backend end to end before adding multiple backends. Vulkan is a sensible first cross-vendor target; later D3D12 and Metal providers should be separate adapters, not conditionals spread through the core. Keep the CPU reference renderer available in builds without a GPU provider.

The render graph should declare passes and resource reads/writes, validate hazards, compute dependencies and produce a stable execution plan. Add features in measured stages: sprite batching, mesh submission, depth, PBR, shadow maps, HDR tone mapping, post-processing, then temporal features. Do not advertise a GPU path based on descriptors or placeholder functions.

## 8. Asset and project pipeline

Reuse the existing HYRPAK1 package format and add typed asset metadata rather than creating a competing pack format. Required pipeline work:

- glTF/GLB mesh and animation import;
- PNG/JPEG source texture import, with KTX2 as an optional cooked GPU texture representation;
- shader source compilation and reflected metadata;
- sprite atlas/tilemap generation;
- skeleton/clip validation and thumbnail/preview generation;
- dependency graph, content hashes, import receipts and incremental recook;
- streaming by bounded chunks, cancellation and atomic package publication.

The importer runs with strict byte/count/depth/time limits. Reject malformed or unsupported assets with stable diagnostics and a safe next action. The editor must distinguish source assets, imported cache data and cooked package outputs.

## 9. Editor experience

The main workspace should offer dockable panels: Scene Hierarchy, 2D/3D Viewport, Inspector, Asset Browser, Timeline, Graph Editor, Animation/Rig view, Console and Profiler.

Viewport requirements:

- 2D/3D mode switch and independent camera navigation;
- select, multi-select, move, rotate, scale, pivot and parent tools;
- world/local axes, snapping, grid, safe overlays and debug draw;
- orthographic/perspective camera previews and multi-view layouts;
- visible render modes: wireframe, unlit, material, lit, normals and collision;
- frame selected, focus camera, bookmarks and reproducible capture.

Property inspector changes must be validated and applied through native commands. Keep selection and transient UI state in the C# host; keep serialized scene truth in the document/runtime. The editor bridge is versioned and bounded. Long import or render jobs must be cancellable and report progress without blocking the UI thread.

## 10. Portfolio integration — reuse responsibilities, not duplicate runtimes

| Project | Valid contribution | Boundary |
|---|---|---|
| Reaper | Typed authoring commands, deterministic policy, project manifests, validation and CLI workflows | Does not become the renderer or second world |
| DIND | Storyboard/shot plans, production dependencies, timeline intent, render profiles and delivery manifests | A valid plan is not a rendered frame or animation |
| Noi | Local playback, frame review and visual look-development/QC | Does not replace the HYR viewport or rendering backend |
| VentuSample | Semantic cue-to-audio mapping, sample assets, DSP and offline audio render | Audio creation/mixing remains outside HYR |
| Kaskad | Reproducible numeric fixtures for curve sampling, transforms and finite geometry cases | Research fixtures do not silently become production math |
| Duck | Native clock, input, window/surface, session and device capabilities | Host integration stays outside the kernel and behind explicit contracts |
| Builder-UPT | Reproducible build plans, artifact verification and packaging | Build receipts identify the exact toolchain and commit |
| SAM | CI evidence, PR checks, guarded merge and remote-state reconciliation | Never bypass GitHub branch protections |

Use each repository only where its real capability matches the task. Import code only with provenance and license compatibility. Prefer versioned data contracts over shared mutable state.

## 11. Implementation sequence

### Wave A — correct foundation
- Reconcile documentation with the existing optional Jolt adapter and CPU 3D renderer.
- Define scene graph, typed property IDs, animation clip schema and tick/timebase rules.
- Add golden fixtures for current 2D sprites, camera, render primitives and optional Jolt behavior.
- Version the editor bridge before adding new editor commands.

### Wave B — complete 2D motion authoring
- Add typed keyframe/property tracks, curves, markers and deterministic event semantics.
- Build Dope Sheet and Graph Editor, range editing, auto-key and transactional undo.
- Add 2D rigs, path shapes, masks, tilemap tooling and onion-skin preview.
- Add timeline save/load and import/export fixtures.

### Wave C — real 3D authoring
- Add hierarchical transforms, 3D scene serialization, gizmos, cameras, materials and mesh components.
- Add glTF/GLB import with bounded validation, thumbnails and asset references.
- Surface the opt-in Jolt backend in the editor with explicit build/capability diagnostics.
- Add skeleton and physics debug views.

### Wave D — qualified hardware rendering
- Implement one full GPU provider and render graph.
- Prove device/surface creation, resize, resource destruction, device-loss recovery and shader/pipeline caching.
- Add GPU sprite batching, meshes, depth, PBR, shadow maps and capture tooling.
- Keep CPU parity fixtures and headless fallback.

### Wave E — professional 2D/3D animation
- Add 2D skeletal animation, 3D skeletal animation, morph targets and blending.
- Add root motion, retargeting, IK and constraints with debug visualization.
- Add nested compositions, path/camera animation, particles and render queue.
- Export image sequences and deterministic manifests; integrate DIND/Noi/VentuSample through data contracts.

### Wave F — release qualification
- Build and test on supported Windows and Linux toolchains; add macOS only when a real host/provider is available.
- Run strict warnings, unit/contract/integration tests, ASan/UBSan and parser fuzzing.
- Capture reference scenes at 1080p, 1440p and 4K; report CPU/GPU frame time, memory, import duration and render throughput.
- Publish build manifest, source provenance, dependency versions, hashes, known limitations and a real application capture.

## 12. Acceptance gates

A feature is not complete because a header or button exists. Each wave must provide implementation on the branch; unit and contract tests for valid, invalid, capacity, cancellation and stale-handle cases; deterministic golden tests where authoritative state is affected; integration tests through the real editor bridge/provider; exact build command, toolchain, platform and commit SHA; performance measurements with workload/host details; and documentation that separates implemented, experimental and planned behavior.

Minimum scenario set:

1. Build a 2D sprite scene, animate transform/color/frame events, scrub and export a frame range.
2. Build a 2D rig, preview IK, save/reopen and verify identical keyframe timing.
3. Import a glTF character, inspect skeleton/morphs, blend idle/walk/run and retarget a second skeleton.
4. Build a 2.5D scene with parallax layers, perspective camera and depth-aware particles.
5. Build a 3D scene with PBR materials, lights, shadows, physics bodies and camera animation.
6. Render the same deterministic scene headlessly and in the editor, then compare defined reference outputs.
7. Interrupt an import/render job and prove cancellation leaves no partially published package.

## 13. Explicit non-goals

- No second simulation engine in the editor.
- No audio DSP/mixer/device backend in HYR.
- No claim that the present CPU renderer is GPU-accelerated.
- No claim that the optional Jolt adapter is deterministic across platforms or automatically suitable for rollback/lockstep.
- No arbitrary native code execution from imported assets or scripts.
- No source transfer from portfolio repositories without provenance and license checks.

**Operating rule:** build one coherent 2D/2.5D/3D engine and authoring workflow, preserve clear ownership, and promote a capability to implemented only when code, tests and evidence all exist.
