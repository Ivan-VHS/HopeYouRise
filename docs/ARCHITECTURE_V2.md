# HopeYouRise architecture v2 — one runtime, federated tools

## Runtime flow

~~~
C# / Avalonia editor
  ├─ scene document and local file dialogs
  ├─ hierarchy, inspector, timeline and console
  └─ versioned C ABI (hyr_editor_bridge)
               |
               v
       HYR C17 native runtime
  ├─ generation-qualified world/entity handles
  ├─ bounded Q16.16 fixed-step simulation
  ├─ collision/physics foundations
  ├─ scene save/load and edit-command history
  ├─ deterministic frame/draw-list construction
  └─ CPU ARGB8888 reference viewport
               ^
               |
       Reaper gameplay policy
  ├─ typed game commands and scene policy
  ├─ deterministic action/state rules
  └─ source-level validation and diagnostics

Duck host services (clock/input/session/window/surface/device)
VentuSample audio production and DSP
Potreby and other consuming games (their own domain truth)
~~~

## Editor/native boundary

The public editor contract is engine/hyr/include/hyr/hyr_editor_bridge.h. The C# interop layer mirrors only that ABI. The bridge is deliberately synchronous and bounded: callers pass pixel and scene buffers; the native library does not open files, create windows, poll devices, spawn workers or run audio.

The editor creates one native session per open scene. The document world is the authoritative mutable scene state. A scene reset or load advances world_id, invalidating handles from the previous document. Entity slots also carry generations. No raw pointer is exposed to C#.

The C# host owns:
- file picker interactions and scene byte streams;
- UI layout, keyboard focus and editor commands;
- native library location and load diagnostics;
- pixel-buffer lifecycle and Avalonia presentation;
- explicit play/pause timing requests.

The HYR core owns:
- bounded scene/world state;
- fixed-step simulation and physics results;
- transform/entity validation;
- draw command generation and CPU reference rendering;
- scene serialization and local undo/redo state.

The bridge is not a GPU backend. A later renderer must consume validated HYR render intent through a versioned provider ABI and prove target resource lifecycle, surface loss and device reset.

## Cross-repository boundaries

| Repository | Owns | HYR relationship |
|---|---|---|
| Reaper | Reaper compiler/toolchain, gameplay and scene policy | Canonical language and deterministic policy source |
| DAK / Duck | OS/session, input, clock, windows, surfaces, compositor and device services | User-space host provider; no kernel coupling |
| Pytyliki | Native C11 diagnostics, measurements and bounded mechanisms | Optional diagnostics/benchmark integration, never a second game runtime |
| VentuSample | Audio projects, assets, DSP, sample creation, mixing and offline output | Semantic audio-cue consumer |
| Potreby | Its own fighting-game state and content | Read-only presentation/preview adapter only |
| OPlague | Read-only device/package evidence and approved management flows | Optional device capability evidence; never a runtime authorization source |
| Kaskad | Exact mathematical research and reproducible numerical checks | Finite fixed-point review fixtures |
| DIND | Video/animation projects, shot graphs and production orchestration | Optional clip/event export consumer |
| Noi | Offline media viewing and visual review | Optional frame-capture review target |
| Builder-UPT | Reviewed local build plans and release packaging | Reproducible CMake/.NET build recipe |
| SAM | Auditable CI and GitHub delivery control | Evidence/merge gate; GitHub branch protection remains authoritative |
| Kungen | Martial-arts curriculum and movement education | Optional safe movement/timing vocabulary source |

## Maturity honesty

The CPU reference viewport and editor bridge are not a production hardware renderer. This increment does not complete arbitrary 3D collision, 3D rigid-body simulation, GPU resource management, shader compilation, asset streaming, multiplayer matchmaking or every 2D/3D authoring tool. Each capability moves to implemented only with owning code, failure-path tests and exact target evidence.


## Memory and scheduling contracts

HYR memory providers borrow all backing storage from the host. Frame scratch arenas reset in O(1); fixed-size pools use an intrusive free list plus a caller-owned state bitmap; slab classes select the smallest preinitialized pool that satisfies size and alignment. The optional journal is explicit instrumentation, not a process-wide malloc/free hook.

The system graph remains the source of dependency and resource-conflict truth. hyr_system_plan_dispatch submits one safe batch at a time to a host executor, which may use its own worker pool and must join before the next batch. HYR does not claim to ship a built-in work-stealing scheduler yet. This preserves the C ABI boundary and keeps thread creation policy with the host.
