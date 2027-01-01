# HYR engine portfolio delivery v1

**Task ID:** 2027-01-01-hyr-engine-consolidation  
**Repository role:** canonical reusable game-engine runtime  
**State:** implementation artifacts imported; native CI and portfolio gate await observed runs

## Consolidated runtime

The repository owns a standalone bounded C17 runtime under engine/hyr. The imported source covers fixed-step world/entity lifecycle, Q16.16 simulation foundations, deterministic state digest, stable draw-list generation, CPU ARGB8888 reference rendering, texture registration and bounded BMP import, limited AABB physics/collision, CPU 2D/3D helper algorithms, 35 rendering techniques, tick-based clip animation, scene save/load/edit history and local snapshot/input timeline primitives.

CMake wires the non-audio sources into one static library and five native test executables. The GitHub Actions workflow builds with AddressSanitizer/UndefinedBehaviorSanitizer and runs CTest.

## Policy and research sources

Selected Reaper policy source snapshots are preserved under integrations/reaper with relative import layout, including game command policy, graphics/input/physics/network/auth/storage descriptors, HopeYouRise architecture/combat/presentation policies, 0–100 roadmap catalog, fighter profile, examples and conformance tests.

The archive directory preserves earlier HYR v1/v2 architecture documents. docs/IMPLEMENTATION_STATUS.md remains the present-day feature-status authority.

## Integration authorities

- Reaper: language/toolchain, deterministic gameplay policy and versioned contracts.
- Duck: host session, input, clock, window/surface, device and process providers through user-space adapters. Duck source code is not redistributed here.
- Potreby: independent game and authoritative match state; HYR can receive a read-only presentation snapshot.
- VentuSample: creative audio, cues-to-samples mapping, DSP and audio rendering. HYR includes no audio runtime.
- DuckBridge / Illidia: launch and compatibility orchestration, separate from the engine.

## Current limitations

This import does not claim production Vulkan, Direct3D 12, Metal or WebGPU; complete general 3D physics; full editor/content pipeline; authenticated online transport/matchmaking; kernel privilege; or finished 2D/2.5D/3D feature parity.

## Verification record

The import's source files and task artifacts have been written to GitHub. Source test programs have not yet been executed in this task session. The native CTest/ASan/UBSan workflow and Reaper's remote 13-repository work-order gate must report their actual outcomes before this task can be marked verified.
