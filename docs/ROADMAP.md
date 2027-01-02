# HopeYouRise roadmap

**Product target:** one reusable engine and desktop authoring studio for 2D, 2.5D, 3D, animation and motion graphics. The editor must not introduce a second simulation runtime. See [Visual Authoring & Motion Studio v1](HYR_VISUAL_MOTION_STUDIO_V1.md) and its [Russian edition](HYR_VISUAL_MOTION_STUDIO_V1.ru.md).

## Stage 1 — deterministic core and editor connection

- [x] Standalone bounded C17 runtime and CPU reference renderer foundations
- [x] Scene save/load, transform edit history, sprite-frame animation and rollback primitives
- [x] Versioned editor-facing C ABI and focused native test
- [x] C# / Avalonia desktop editor shell connected to the native library at source level
- [x] Optional Jolt 5.6.0 C-ABI 3D physics adapter exists in source, including supported body shapes, fixed/hinge joints, raycast and linear-cast CCD
- [ ] Exact-commit CMake/CTest/ASan/UBSan result for the full default build
- [ ] Exact-commit .NET 10 / Avalonia build and native-library load smoke test
- [ ] Exact-commit opt-in Jolt build and physics test result on supported toolchains

The Jolt checkbox records source presence only. It does not mean the optional backend is enabled in the default build, validated on every platform, deterministic across platforms or suitable for rollback/lockstep.

## Stage 2 — 2D authoring and Motion Studio

- [ ] Versioned scene graph with stable IDs, parent/child relationships, hierarchy validation and local/world transforms
- [x] Initial bounded C17 property-track evaluator with Q16.16 values and Step/Linear/Smoothstep interpolation (focused strict C17 + ASan/UBSan checks passed locally)
- [ ] Typed property tracks wired to transform, color, opacity, UV, visibility and draw order
- [ ] Rational frame-rate/timebase model, tick mapping, subframe evaluation and deterministic/presentation track separation
- [ ] Multi-track timeline, Dope Sheet, Graph Editor, Bezier/Hermite curves, markers and clip retiming
- [ ] Scrub, frame-step, loop range, auto-key, snapping, range edits and transactional undo/redo
- [ ] Sprite atlases, flipbooks, pivot editing, nine-slice, onion skin and frame-event authoring
- [ ] 2D rigs, bone hierarchy, weighted mesh deformation, IK and path constraints
- [ ] Tilemap, vector shapes, masks, text/SDF and compositing tracks
- [ ] Editor bridge v2 commands, schema migration and round-trip tests

## Stage 3 — 3D scene authoring and asset pipeline

- [ ] Hierarchical 3D transforms, gizmos, snapping, selection, multiselect and camera navigation
- [ ] Mesh/material/skin/camera/light components and versioned 3D scene serialization
- [ ] glTF 2.0 / GLB import with bounded validation for buffers, accessors, hierarchy, skins, morphs, animation and textures
- [ ] Asset browser, import queue, metadata, thumbnails, dependency graph and content hashes
- [ ] Extension of the existing HYRPAK1 package pipeline for cooked meshes, textures, shaders and animation data
- [ ] PBR material authoring, environment lighting, shadow setup and render-mode inspection
- [ ] Jolt build/capability detection and editor controls for supported bodies, constraints, raycasts and CCD
- [ ] Physics debug draw, collision layers, character-controller acceptance scenarios and recovery tests
- [ ] 2.5D scene mode with depth layers, parallax, camera projection and explicit gameplay/presentation ownership

## Stage 4 — qualified rendering backend

- [ ] Renderer-neutral provider ABI with capability query, versioning and generation-qualified resources
- [ ] One end-to-end hardware backend, starting with a measured Vulkan target
- [ ] Device/surface/swapchain lifecycle, resize, fences, frames-in-flight and device-loss recovery
- [ ] Shader compilation/reflection, pipeline cache and render graph with validated resource hazards
- [ ] GPU sprite batching, mesh submission, depth, instancing, frustum/visibility culling and LOD
- [ ] PBR lighting, shadow maps, HDR tone mapping and post-processing
- [ ] CPU reference/headless parity fixtures and real GPU captures
- [ ] p50/p95/p99 frame-time, GPU-memory and render-throughput gates on named hardware

D3D12 and Metal remain separate future providers. Do not advertise GPU acceleration until the provider passes the complete device, presentation, recovery and measurement gates.

## Stage 5 — professional 2D/3D animation and motion graphics

- [ ] 3D skeletons, inverse-bind matrices, skinning and morph-target animation
- [ ] Animation state machines, blend spaces, additive layers, masks and transition rules
- [ ] Root motion, retargeting, CCD/FABRIK IK, look-at and two-bone constraints
- [ ] Unified 2D/3D animation timeline for cameras, lights, materials, text, shapes, particles and transforms
- [ ] Path animation, camera rails, nested compositions, procedural effects and motion-graphics controls
- [ ] Deterministic event semantics, read-only scrubbing and replay fixtures
- [ ] Numbered image-sequence export, render ranges and versioned render manifests
- [ ] Optional local video provider integration through DIND/Noi contracts; no duplicated audio engine

## Stage 6 — production, integration and release qualification

- [ ] Reaper typed authoring commands, project policy, diagnostics and build manifests
- [ ] Duck user-space host/session/input/window/surface integration through versioned contracts
- [ ] DIND storyboard/shot/render-plan handoff and delivery manifests
- [ ] Noi local frame review and look-development/QC handoff
- [ ] VentuSample semantic audio-cue handoff; audio DSP and mixing remain outside HYR
- [ ] Kaskad reproducible numerical fixtures for curve/transform edge cases where useful
- [ ] Builder-UPT reproducible build plans, artifact verification and packaging
- [ ] SAM evidence gates, guarded PR merge and remote-state reconciliation
- [ ] Windows/Linux build matrix, sanitizer/fuzzing runs, clean-machine install and provenance evidence
- [ ] Real editor captures and reference scenes at 1080p, 1440p and 4K, linked to exact commits

Audio DSP, sample creation and mixing remain owned by VentuSample. A plan, API descriptor, editor panel or architecture document is not evidence that a runtime feature is complete.
