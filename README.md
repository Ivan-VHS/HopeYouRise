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

## Next native integration layers

The existing runtime is the foundation for further native systems. GPU device presentation and shader toolchains, general 3D physics/CCD/joints, navmesh building/querying, authenticated online transport and matchmaking, and full graphical authoring tools need concrete backend integration and target-level conformance. Reaper contracts are not substitutes for those native providers.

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
