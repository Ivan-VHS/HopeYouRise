# HopeYouRise Render Graph and Cinematic Pipeline v1

**Status:** implemented foundation / hardware execution pending  
**Task:** `2027-01-01-hyr-cinematic-render-graph-v1`  
**Engine ownership:** HopeYouRise owns the backend-neutral C17 graph compiler and frame-plan contract. DAK owns OS-facing surface/device providers. Reaper owns declarative game/render policy. Consuming games own their authored content and gameplay meaning. VentuSample remains the exclusive owner of audio DSP and output.

## 1. Purpose

This increment adds a bounded render-graph compiler to the native C17 runtime. It turns a caller-authored frame graph into a deterministic pass order, dependency masks, resource transition records and transient-resource lifetime/alias assignments.

The graph compiler is deliberately backend-neutral. It does not create a Vulkan, Direct3D 12, Metal or WebGPU device; allocate a GPU heap; compile shaders; acquire a swapchain; issue command buffers; or present a frame. The existing CPU renderer remains the portable reference path while hardware providers are integrated and qualified separately.

## 2. Frame pipeline target

The stage identifiers establish a shared vocabulary for the later graphics implementation:

1. Depth prepass.
2. Cascaded/omnidirectional shadow passes.
3. G-buffer material capture.
4. Ambient occlusion.
5. Direct and multi-bounce lighting.
6. Volumetric fog and light shafts.
7. Planar, screen-space and probe reflections.
8. Transparency and particle composition.
9. HDR bloom extraction and blur.
10. Temporal anti-aliasing / temporal upscaling.
11. ACES or AgX tone mapping and color grading.
12. SDF UI and diegetic interface composition.
13. Final surface presentation.

A pass uses the stage tag as metadata. The compiler does not impose an unconditional stage order: explicit dependencies and resource hazards define the actual graph. This allows depth, shadows, compute lighting, post-effects and asynchronous work to be scheduled according to the declared resources and backend capabilities.

## 3. Native API

Public header: `src/engine/hyr/include/hyr/hyr_render_graph.h`  
Implementation: `src/engine/hyr/src/render_graph.c`  
Regression suite: `src/engine/hyr/tests/test_render_graph.c`

The API is caller-owned and bounded:
- Up to 64 resources and 64 passes, represented by 64-bit access/dependency masks.
- Resource descriptors include dimensions, format, sample count, usage flags and import/transient/export lifetime flags.
- Pass descriptors include read/write masks, explicit dependencies, pass kind, stage, capability requirements and optional async-compute queue selection.
- The compiled plan contains a stable pass order, merged dependency masks, resource barriers, live ranges, transient alias slots and an estimated transient byte count.
- Compilation is fail-closed and writes the output plan only after the entire graph validates.

A typical graph is constructed with a resource array, a pass array and a capability mask, then passed to `hyr_render_graph_compile`. A consumer must inspect the returned status before using the plan.

## 4. Validation and scheduling rules

The compiler rejects:
- Null or over-capacity graphs, zero/duplicate resource and pass identifiers, invalid dimensions/formats/sample counts and unknown flags.
- Resource usage that cannot support the requested read/write operation.
- Same-pass read/write feedback, malformed dependency masks, self-dependencies and cycles.
- Reads of uninitialized resources before a writer.
- Async compute on non-compute passes or on a backend that does not advertise that queue.
- Required backend capabilities absent from the supplied capability mask.
- Transient resources marked as exported, imported resources without initialized contents, and exported resources without a producer.

Scheduling proceeds in two passes. First, explicit dependencies are topologically sorted. Resource accesses are then visited in that valid order to add read-after-write, write-after-read and write-after-write edges and transition records. A final topological sort produces the executable order. This permits an explicit dependency to order a writer before a reader even when the consumer listed the reader first.

Imported initialized resources receive an external-to-queue transition. Queue changes are preserved in the barrier record so a future backend can translate them into its native synchronization model.

## 5. Transient memory planning

Transient resources receive first/last pass positions. Compatible resources (same dimensions, format and sample count) can reuse an alias slot only when the previous lifetime ends strictly before the next lifetime begins. Imported, exported and non-transient resources never receive transient alias slots.

The reported heap byte count is a lower-level format estimate: width × height × bytes-per-pixel × sample-count. It does **not** include backend-specific row alignment, tiling, compression metadata, residency granularity, heap alignment, depth/stencil vendor layouts or allocation overhead. A native backend must replace or qualify this estimate using its own resource-footprint queries before allocating memory.

## 6. Capability model

The public mask currently distinguishes graphics, compute, transfer, asynchronous compute, HDR, multiview, ray tracing and mesh shaders. These are requirements advertised by a backend, not claims that a backend exists. A pass with a missing capability is rejected as unsupported rather than silently downgraded.

Quality profiles should be resolved before graph compilation:
- Low: CPU/reference or simplest graphics path, reduced render scale, no optional volumetrics/reflections.
- Medium: PBR materials and essential shadow/post effects.
- High: volumetrics, reflections, temporal AA and HDR bloom when supported.
- Ultra: advanced ray tracing/mesh shading or highest-quality options only when a real provider reports and verifies the capability.

Dynamic resolution and effect budgets must preserve deterministic simulation: rendering cadence, exposure, camera effects and post-processing never advance or mutate authoritative world state.

## 7. Planned effect and material systems

These systems belong in later implementation increments and must be wired as real graph passes with tests, not just configuration names:

| System | Intended implementation | Required evidence |
|---|---|---|
| Volumetric lighting | froxel or volume-grid integration, light injection and temporal reprojection | reference scenes, energy/temporal stability tests, GPU captures |
| Global illumination | screened radiance cache or voxel cone tracing behind capability gates | leak tests, cache invalidation tests, performance captures |
| PBR materials | albedo, normal, roughness, metallic, AO, height/displacement and emissive channels | material conformance scenes and texture import tests |
| Shadows | cascaded directional maps, point-light cube faces, PCF/PCSS and cache invalidation | cascade stability and acne/peter-panning regression scenes |
| Reflections/wetness | SSR, planar water pass, probes, Fresnel and puddle masks | roughness edge cases and temporal stability scenes |
| Atmosphere/weather | height fog, local volumetric volumes, sky scattering and deterministic weather inputs | density/fog boundary tests and GPU timing |
| Post-processing | TAA with motion vectors, bloom, LUT grading, DOF, motion blur and lens effects | raw HDR / pre-grade / final frame baselines |
| GPU particles | compute simulation, collision, force fields, ribbons and distance LOD | deterministic seed tests and GPU budget captures |
| Animation | IK, blend trees, root motion, layering and procedural secondary motion | pose continuity and deterministic playback tests |
| Tools | renderdoc-style capture hooks, pass inspection, resource lifetime view and frame-time telemetry | machine-readable capture receipts and repeatable benchmarks |

The order of work should follow backend readiness. For example, TAA requires stable motion vectors and history resources; volumetric effects require depth and lighting inputs; SSR requires depth, normals and roughness; actual multi-bounce GI requires a qualified GPU compute/storage path.

## 8. Cross-repository boundaries

- **DAK:** host device/surface lifecycle, native GPU provider ABI and platform-specific driver/runtime capabilities.
- **Reaper:** game-facing render policy, graph profile admission, stage configuration and portfolio conformance.
- **OPlague:** driver/compiler/device identity, signed package provenance and hardware qualification evidence.
- **Kaskad:** byte-count bounds, barrier ordering invariants, lifetime aliasing properties and reference vectors.
- **SAM:** release/merge gates bound to exact source commits and verification receipts.
- **Pytyliki / Builder-UPT:** native measurement and reproducible build/test harnesses.
- **DIND / Noi / Kungen / Potreby / VentuSample:** shot handoff, frame review, movement/comfort education, consumer-game visual profiles and audio-event presentation cues respectively.

No repository copies the HYR native graph compiler. Each contributes an adapter, contract, verifier, evidence or consumer profile according to its ownership.

## 9. Verification

The focused graph suite covers:
- deterministic topological order and explicit dependency reordering;
- read/write hazards, queue transitions and imported-resource barriers;
- read-before-write, same-pass feedback and dependency cycles;
- unsupported async-compute/ray-tracing capabilities;
- resource usage validation and invalid combinations;
- transient lifetime aliasing and exported-resource isolation;
- all 64 resource-mask bits and atomic output preservation on error.

Locally executed against the graph source:
- strict C17 compile with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`: passed;
- AddressSanitizer and UndefinedBehaviorSanitizer test run: passed;
- Clang static analysis: no diagnostics.

The repository-wide CMake/CTest suite and GitHub Actions must still run on the branch head. A real GPU backend, shader compiler, hardware timing and visual-regression scenes remain separate qualification gates.

## 10. Acceptance criteria for this increment

- The public C17 API is in the HYR include tree.
- CMake builds the graph compiler into `hyr` and registers `test_render_graph`.
- The focused suite passes strict C17 and sanitizer builds.
- Invalid graphs fail closed without partially overwriting the output plan.
- The status and maturity documentation explicitly distinguish graph planning from GPU execution.
- No GPU vendor feature is considered available unless the active provider advertises it and CI/hardware evidence backs the claim.
