# HYR engine portfolio delivery v1

**Task ID:** 2027-01-01-hyr-engine-consolidation  
**Repository role:** canonical reusable game-engine runtime and editor  
**State:** native/editor source and CI artifacts committed to PR #6; exact-commit build and portfolio-gate outcomes pending

## Consolidated runtime

The repository owns a standalone bounded C17 runtime under engine/hyr. The source covers fixed-step world/entity lifecycle, Q16.16 simulation foundations, deterministic state digest, stable draw-list generation, CPU ARGB8888 reference rendering, texture registration and bounded BMP import, limited AABB physics/collision, CPU 2D/3D helper algorithms, 35 rendering techniques, tick-based clip animation, scene save/load/edit history and local snapshot/input timeline primitives.

CMake builds the static runtime, a shared editor bridge and six native test executables. The bridge exports ABI version 1 and a bounded C ABI for session lifecycle, generation-qualified entity handles, scene commands, undo/redo, scene serialization, fixed-step advance and caller-owned CPU render surfaces. Scene load is transactional and rotates world identity so handles from the prior document become stale.

## Desktop authoring shell

editor/HyrEditor is a C# / .NET 10 and Avalonia desktop application. The current connected slice contains:
- scene hierarchy and entity count;
- sprite creation/deletion and transform inspector;
- fixed-step play/pause and tick display;
- CPU ARGB8888 viewport through the native ABI;
- undo/redo and bounded scene save/load through host-side file dialogs;
- console, asset-status, Reaper and VentuSample integration panels.

The editor is not yet a full production authoring suite. Prefabs, component schemas, full asset browser/import queue, package cooker/streaming, Reaper source editor/debugger, animation graph authoring and complete 3D scene editing remain staged work.

## Technology and ownership

- C17: only authoritative HYR simulation/world runtime.
- Reaper: game language, deterministic gameplay policy, typed commands and validation.
- C# / .NET 10 + Avalonia: desktop editor, project UI and host-side document workflow.
- C++20: reserved for an optional isolated native provider when a concrete platform/API requires it.
- Rust: reserved for a bounded offline asset/package verification worker when justified.
- Zig: reserved for cross-target build/toolchain orchestration where it provides a measured advantage.

Python is not part of the engine/editor stack. C++/Rust/Zig are optional provider/tool choices, not duplicate runtimes.

## Integration authorities

- Reaper: language/toolchain, deterministic gameplay policy and versioned contracts.
- Duck (DAK): host session, input, clock, window/surface, device and process providers through user-space adapters.
- Potreby: independent game and authoritative match state; HYR can receive a read-only presentation snapshot.
- VentuSample: creative audio, cues-to-samples mapping, DSP, mixing and rendering. HYR includes no audio runtime.
- Pytyliki: read-only host/performance diagnostics and benchmark fixtures.
- OPlague: read-only graphics-device/driver evidence, not proof of runtime backend support.
- Kaskad: fixed-point numerical analysis and reference fixtures.
- SAM: auditable delivery and CI receipts.
- Kungen: safe educational timing/movement material.
- DIND: animation/video handoff manifests.
- Noi: reference-frame review.
- Builder-UPT: reproducible build and release-plan integration.

One mutable simulation world must have exactly one authority. Audio production and output remain outside HYR.

## Current limitations

This increment does not claim production Vulkan, Direct3D 12, Metal or WebGPU; complete general 3D physics; full asset cooker/streaming; authenticated online transport/matchmaking; kernel privilege; or finished 2D/2.5D/3D feature parity. CPU 3D helper algorithms are not a hardware renderer.

## Verification record

Native tests and the desktop editor have been wired into .github/workflows/hyr-engine.yml with C17 strict warnings, ASan/UBSan, CTest and .NET restore/build/publish. Exact-commit workflow results must be observed before the implementation is marked verified. Reaper's remote 13-repository work-order gate must also report its actual outcome.
