# HopeYouRise Engine Roadmap — 0 to 100

This roadmap consolidates the hybrid 2D / 2.5D / 3D engine blueprint from the ChatGPT Library and the source repositories. Statuses below reflect available code and tests, not roadmap prose.

| Stage | Scope | Current status |
|---|---|---|
| 0–10 | C17 core, fixed-step clock, fixed-point math, bounds, memory contracts | **Foundation implemented** |
| 11–20 | World/entity identity, components, scene serialization, snapshot history | **Partial; fixed-capacity model** |
| 21–30 | Keyboard/gamepad normalization, action mapping, SOCD, input buffer | **Policy/host contracts; native host incomplete** |
| 31–40 | Shared render intents, 2D CPU renderer, 2D/3D CPU primitives | **CPU reference path implemented; GPU provider open** |
| 41–50 | Orthographic, rail/perspective and free 3D camera rigs | **Math and projection policy; camera runtime/tooling staged** |
| 51–60 | 2D/3D collision, broadphase, rigid-body response, character controllers | **2D AABB response and 3D AABB query/contact foundation; no full 3D solver** |
| 61–70 | Sprite animation, frame events, combat presentation, AI contracts | **Sprite timeline and Reaper policies; full skeletal graph staged** |
| 71–80 | Scene editor, asset cooker, hot reload, profiling and debugging | **Scene serialization/command history only; full editor and cooker open** |
| 81–90 | Replay, rollback, online sessions, replication and save migration | **Local snapshot/input primitives; production networking and persistence open** |
| 91–100 | GPU qualification, packaging, cross-platform release and tooling | **Release architecture specified; target qualification open** |

## Vertical delivery order

1. Lock source tree, CMake and sanitizers; verify every imported native target.
2. Finish CPU/reference renderer conformance and add a render-frame fixture suite.
3. Add deterministic spatial indexing and fixed-point character-controller contracts.
4. Qualify one true GPU provider end-to-end before adding more backends.
5. Complete asset package validation, bounded decode, cancellation and transactional hot reload.
6. Add input normalization, device mapping and host-event fixtures.
7. Evolve sprite timeline to skeletal/retargeted animation only when a real consuming game needs it.
8. Add editor/inspector interfaces around the existing scene command model.
9. Complete local save/replay round-trips before online transport or rollback networking.
10. Qualify release artifacts on declared hardware and publish measured evidence.

## Acceptance law

A stage cannot be marked complete by a concept sheet, spreadsheet, manifest, design document, stub, parser pass or adapter signature alone. It needs owned implementation, negative and boundary tests, failure behavior, reproducible build and target evidence.
