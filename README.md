# HopeYouRise Engine (HYR)

**HopeYouRise** is a reusable game-engine project. **HYR** is its standalone C17 runtime. It is not a game-specific product build: consuming games own their characters, rules, levels, assets, campaigns and balance.

This repository combines deterministic simulation, CPU rendering, Reaper-owned game policy, asset authoring/runtime services, and explicit native host adapters.

## Native runtime

The C17 core currently provides:

- caller-owned world storage, generation-qualified entity handles, fixed-step Q16.16 simulation and deterministic state hashing;
- renderer-neutral draw commands and a CPU ARGB8888 reference renderer;
- texture registration, bounded BMP import and 2D/3D CPU graphics/geometry utilities;
- bounded 2D AABB contact response, 3D AABB contact/query foundations and fixed-tick sprite animation;
- scene save/load, transform command history, rollback snapshots and ordered input timelines.

## Asset pipeline

The new HYRPAK1 asset pipeline is executable, not just a file-format proposal:

- `hyr-pack-cook` reads named input files and produces a deterministic package;
- assets are sorted by canonical path, assigned stable IDs and encoded as raw bytes or RLE when that reduces size;
- package open validates names, path traversal, IDs, offsets, payload overlap and codec constraints;
- CRC32 protects decoded asset contents from accidental corruption;
- memory-backed reads and callback-backed file streaming support bounded range reads without loading an entire asset into memory.

Example:

~~~sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure

build/hyr/hyr-pack-cook build/assets.hyrpak \
  textures/title=assets/title.rgba \
  scenes/intro=assets/intro.scene
~~~

The file-backed reader accepts a host `read_at` callback so desktop, virtual file, archive and remote-storage adapters can share the same validated package index.

## 3D physics and navigation backends

HYR exposes native C interfaces over pinned third-party backends:

- `HYR_ENABLE_JOLT_PHYSICS=ON` builds the [Jolt Physics 5.6.0](https://github.com/jrouwe/JoltPhysics/tree/v5.6.0) adapter: dynamic/static/kinematic rigid bodies, box/sphere/capsule/convex-hull shapes, linear-cast CCD, fixed and hinge constraints, forces/impulses, state access and ray queries.
- `HYR_ENABLE_RECAST_NAVIGATION=ON` builds the [Recast Navigation 1.6.0](https://github.com/recastnavigation/recastnavigation/tree/v1.6.0) adapter: indexed triangle-mesh rasterization, slope/clearance/ledge filtering, agent-radius erosion, region/contour/polygon/detail-mesh generation, Detour nearest-poly, path-corridor and straight-path queries.

Enable and test both native backends together:

~~~sh
cmake -S engine/hyr -B build/integrations -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=ON \\
  -DHYR_ENABLE_JOLT_PHYSICS=ON -DHYR_ENABLE_RECAST_NAVIGATION=ON
cmake --build build/integrations --parallel
ctest --test-dir build/integrations --output-on-failure
~~~

These are real library-backed runtime integrations, but they are optional dependencies rather than mandatory C17 core dependencies. The exact implementation scope is recorded in [implementation status](docs/IMPLEMENTATION_STATUS.md). GitHub CI has a separate job to fetch, compile and exercise both backends.

## Linux host services

On Linux, HYR now includes a native host adapter:

- evdev device open/poll/close with capability validation, nonblocking polling and a bounded event queue;
- dropped-event notification for `SYN_DROPPED`;
- process start through `posix_spawnp` (no shell interpolation), nonblocking status polling and SIGTERM;
- a least-privilege helper that only drops UID/GID and supplementary groups; it never elevates.

These functions are host-side Linux integrations. They do not load a kernel module or silently request elevated permissions. Device nodes and process permissions remain governed by the host operating system.

## Game-domain ownership

| Layer | Owner | Responsibility |
|---|---|---|
| World, entity lifecycle, fixed ticks and CPU reference rendering | HYR | Shared C17 runtime |
| Numerical conformance helpers | HYR Zig module | Pure arithmetic/geometry checks |
| Game-domain rules, policy and replay contracts | Reaper | .rpr modules and validation |
| Clock, window, surface and platform-specific services | Duck host integration / HYR host adapters | Explicit native calls |
| Roster, levels, campaign, authored content and balance | Consuming game | Authoritative game state |
| Creative audio, DSP and audio assets | VentuSample or a separately qualified provider | Outside the HYR runtime |

One mutable simulation world must have exactly one authority. A game may use HYR as its world runtime, or consume a read-only HYR presentation projection; those modes must not compete.

## Remaining integration work

The Jolt and Recast adapters now provide the 3D physics and navigation implementations listed above. The remaining major product layers are hardware graphics presentation and cross-platform shader compilation, authenticated online transport/matchmaking with a session rollback coordinator, and the graphical scene editor/authoring IDE. Reaper contracts remain policy inputs; they are not substituted for native providers.

## Repository guide

- `engine/hyr/` — standalone C17 runtime, public headers, host adapters, tools and native tests.
- `engine/hyr/zig/` — Zig numerical/geometry conformance module.
- `integrations/reaper/` — Reaper-owned contracts and policy source.
- `docs/` — architecture, implementation evidence, staged roadmap and integration guides.
- `provenance/` — source origin, revisions, license and transfer notes.

## License and provenance

The imported HYR/Reaper source is redistributed under Apache-2.0; see LICENSE. Upstream origin and file-level provenance are recorded in `provenance/SOURCES.md`. External host code with a different reuse status is linked, not silently copied.

## Engineering rule

Implementations are wired into the build and exercised by focused tests. Keep platform-specific capabilities behind explicit native adapters and preserve the separation between prototype evidence, integrated code and production qualification.
