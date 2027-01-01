# HYR deterministic runtime expansion v1

This change adds six bounded C17 subsystems and one focused integration test target to the existing HopeYouRise runtime. It also connects previously added editor, scene and replay modules into the native CMake target. All additions use caller-owned fixed-capacity state and explicit failure results.

## Input and fighting-game loop

`hyr_input.h` / `input.c` consume host-normalized device events. Devices are generation-qualified; event sequence and tick order are checked; the event queue is fixed-capacity; focus loss clears held buttons and axes; action bindings map controls into a 32-bit action set; SOCD resolution is explicit; motion recognition supports QCF, QCB, DP and charge commands.

`hyr_combat.h` / `hyr_combat.c` define immutable move descriptors with startup, active and recovery windows and bounded hitboxes. A combat tick consumes one normalized frame per fighter in roster order, resolves clashes before damage, emits hit/block/clash receipts, applies hitstop/stun/knockdown and pushbox separation, then advances move clocks. The world is copied before mutation and committed only when the caller's event buffer can hold the complete event batch.

The combat module is a reusable primitive. A consuming game remains responsible for move authoring, animation data, health/meter/round rules, match authority and balance.

## AI utility planner

`hyr_ai.h` / `hyr_ai.c` evaluate bounded feature terms using explicit linear, inverse, band and step response curves. Action priority and IDs provide stable ordering; cooldowns are tick-based; equal-score choices use a seeded local PRNG. The planner returns command masks to the ordinary game input/admission path. It does not bypass gameplay rules or observe hidden game state.

## Particles and camera

`hyr_particles.h` / `hyr_particles.c` use a fixed 1,024-slot pool, deterministic seeded spawning, Q16.16 velocity/gravity and sorted draw projections. Multi-tick advancement is transactional: arithmetic overflow leaves the original particle system unchanged. Particles are presentation-only and cannot mutate authoritative combat state.

`hyr_camera_rig.h` / `hyr_camera_rig.c` implement group-target framing, viewport-fit zoom, deadzone, smoothing, stage bounds and deterministic seeded shake. Camera output is a projection input; the host still owns surfaces, windows and presentation.

## Deterministic system schedule

`hyr_system_graph.h` / `hyr_system_graph.c` build a deterministic DAG from explicit `after` dependencies, phase order and read/write resource conflicts. A stable topological order is produced, with independent systems assigned the same batch. The included runner is deterministic and sequential; a host may dispatch independent batch entries to its own qualified job system.

## Asset and editor ownership

The existing `hyr_pack.c` / `hyr_pack.h` implementation remains the only HYR package format and provides the HYRPAK1 cooker, strict directory/range validation, raw/RLE codecs, CRC checks and callback-backed range reads. This expansion deliberately does not add a second competing package format.

The existing `editor_bridge.c` / `hyr_editor_bridge.h` provides the stable native C ABI consumed by the C# / Avalonia editor. Scene bytes, pixel buffers and file streams remain host-owned. The desktop editor does not own a second simulation world.

## Failure and capacity behavior

- Invalid IDs, stale device generations, duplicate motion sequence, malformed descriptors and untrusted ranges fail before the relevant state commit.
- Input, fighter, action, particle, schedule and resource tables are bounded.
- Short event/output buffers report required sizes without partially committing the corresponding state transaction.
- CRC32 detects accidental corruption, not malicious tampering or publisher identity.
- State hashes and replay checks are divergence detectors, not cryptographic authentication.
- Platform input, GPU, transport, filesystem and worker execution remain explicit host-provider responsibilities.

## Tests

`test_runtime_expansion.c` exercises QCF and charge recognition, focus loss, SOCD policies, hit/block/clash/pushbox combat behavior, event-buffer atomicity, deterministic AI selection/cooldown, particle lifetime/overflow atomicity, camera group framing/shake and system scheduler ordering/cycle detection. The existing pack, replay, rollback, editor bridge, host and physics tests are retained in the CMake suite.

## 2D broadphase

`hyr_broadphase.h` / `broadphase.c` add a bounded sweep-and-prune AABB candidate generator for up to 256 colliders. Colliders carry entity IDs, generations, category bits and mask bits. The broadphase sorts by min-X, then entity ID and generation; it terminates each sweep once the next min-X reaches the current max-X, checks Y overlap and applies symmetric collision filters.

Pair output is deterministic for a fixed collider set and caller buffer. Insufficient pair capacity reports the required count without writing partial pairs. Spatial queries return entity IDs sorted ascending and use the same all-or-nothing buffer rule. The module returns broadphase candidates only; the existing narrow phase, physics solver or consuming game remains responsible for contact response and gameplay decisions.

The expanded regression fixture also verifies edge-touching exclusion, filter masks, stable pair identities, stale-generation rejection, query ordering and short-buffer atomicity.


## Deterministic grid navigation

`hyr_navgrid.h` / `navgrid.c` add a bounded A* pathfinder over a caller-owned grid of up to 64×64 cells. Each walkable cell has a positive integer traversal cost. The search workspace is caller-owned and contains fixed arrays for g/f scores, parent links, a decrease-key binary heap, closed flags and path reconstruction. No dynamic allocation occurs.

The open heap uses a deterministic ordering: lowest f-score, then higher g-score, then lower linear cell ID. Neighbour order is fixed (north, west, east, south, followed by diagonals). Optional diagonal movement uses an octile heuristic and rejects a diagonal transition when either adjacent orthogonal cell is blocked, preventing corner cutting.

A path result contains ordered linear cell IDs, total integer cost and the grid revision. The function first reconstructs into the caller-owned workspace; it writes the output array only after confirming the caller buffer can hold the full path. A no-path result reports zero nodes and leaves the output array untouched.

The A* layer is a navigation primitive for game AI. Actor movement, steering, dynamic obstacle handling, navmesh generation, crowd avoidance and game-specific decisions remain separate systems.


## Deterministic event bus

`hyr_event_bus.h` / `event_bus.c` provide a fixed-capacity queue for immutable cross-system events. Each event carries a simulation tick, monotonic sequence, optional correlation ID, stable type ID, optional source entity/generation and an inline payload capped at 32 bytes. Records are normalized into a zero-initialized internal representation before they are queued.

The publisher must submit events in nondecreasing tick order. Once a consumer drains through a tick, publishing into that tick or earlier is rejected. `hyr_event_drain_through` first counts the complete eligible prefix; if the caller buffer is too small, it reports the required count without consuming anything. A successful drain copies the batch and removes it atomically. The event bus does not call listeners or perform I/O; game/host consumers decide how to handle each type.
