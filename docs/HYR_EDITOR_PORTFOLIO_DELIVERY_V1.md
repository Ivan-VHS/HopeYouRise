# HYR engine/editor convergence — portfolio delivery

**Task ID:** 2027-01-01-hyr-zig-native-profile  
**Primary owner:** HopeYouRise  
**Coordinator:** Reaper  
**Scope:** all 13 Ivan-VHS repositories

## What now exists in HopeYouRise

The canonical C17 runtime remains the single owner of mutable simulation state. A new versioned editor ABI (v1) exposes session lifecycle, generation-qualified entity operations, scene reset/save/load, fixed-step advance and caller-owned CPU render surfaces. The native test exercises entity list bounds, transform undo/redo, ARGB8888 pixel output, scene round-trip, document identity rotation and stale-handle rejection.

A C# / .NET 10 + Avalonia desktop shell consumes that ABI. Its first usable workflow includes a scene hierarchy, sprite create/delete, transform inspector, undo/redo, fixed-step play/pause, CPU reference viewport and scene file dialogs. The file picker and filesystem operations live in the C# host, not in the native runtime.

The existing Zig 0.17.1 module remains a pure numerical/geometry conformance layer. It does not become a second ECS/world owner.

## Language selection

| Language | Purpose | Current maturity |
|---|---|---|
| C17 | Authoritative HYR runtime and editor ABI | Existing engine plus editor bridge |
| Reaper | Gameplay DSL, deterministic policy, typed commands | Existing policy and toolchain authority |
| C# / .NET 10 | Native desktop editor UI and project workflow | First connected editor slice |
| C++20 | Optional isolated platform/API provider | Reserved |
| Rust | Optional offline asset/package verification worker | Reserved |
| Zig 0.17.1 | Fixed-point and AABB conformance tests | Source added; CI result pending |

Python is excluded from the HopeYouRise engine/editor build path. LuaJIT/Luau is not selected because Reaper already owns gameplay scripting semantics. TypeScript/Electron is not selected for the first desktop editor; C# / Avalonia owns this surface.

## Federated repository ownership

- **Reaper** owns game-language policy, editor command validation and portfolio orchestration.
- **DAK / Duck** owns user-space clock, input, storage/session, window/surface, compositor and device provider lifecycle.
- **VentuSample** owns audio assets, cue-to-sample mapping, DSP, mixing and offline rendering. HYR includes no mixer, DSP graph or audio callback.
- **Potreby** keeps its own authoritative fighting-game state; any HYR scene/presentation transfer is read-only.
- **Pytyliki** contributes read-only processor/render diagnostics and repeatable performance profiles.
- **OPlague** contributes read-only driver/device evidence, never an authorization or backend-support claim.
- **Kaskad** contributes exact fixed-point and transform conversion vectors.
- **SAM** binds CI outcomes and artifact receipts to the exact revision.
- **Kungen** contributes safe movement/timing learning materials, not runtime combat logic.
- **DIND** owns media/timeline interchange manifests.
- **Noi** owns raw-frame visual review and comparison fixtures.
- **Builder-UPT** owns reviewed build and packaging plans.

## Maturity and verification

The editor is a source-integrated vertical slice, not a finished engine IDE. Production Vulkan/D3D12/Metal/WebGPU, complete 3D rigid-body physics, a package cooker/streamer, a Reaper debugger/source editor, prefabs, full component schemas, animation graphs, full 3D authoring and authenticated network transport remain roadmap work.

The dedicated GitHub workflow builds C17 with strict warnings and ASan/UBSan, runs CTest, restores/builds the .NET editor and publishes a Linux x64 bundle. The Zig conformance and Python-free archive workflows remain separately gated. Mark the task verified only after the exact GitHub run conclusions and the Reaper 13-repository gate are observed.
