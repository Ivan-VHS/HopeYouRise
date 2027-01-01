# HopeYouRise VFX and Open Extension Contract v1

## Ownership and intent

The C17 HYR runtime remains the sole owner of particle simulation state. VFX is a bounded presentation subsystem built on top of the existing particle pool; it does not introduce a second world, gameplay rules, audio mixer, operating-system service, network client or hardware graphics backend.

The particle storage limit is explicit in `HYR_PARTICLE_MAX_CAPACITY`. The existing `HYR_PARTICLE_CAPACITY` enum value remains the status returned when that pool is full. This resolves a C preprocessor name collision in the previous public header.

## Implemented runtime surface

- Up to 16 generation-qualified emitters.
- Deterministic fixed-step continuous emission using Q16.16 particles-per-second and an integer remainder accumulator.
- Bounded burst emission and a per-emitter/per-tick ceiling of 128 particles.
- Point, rectangle, horizontal-line, vertical-line and circle spawn shapes.
- Event notifications for emitted, expired and dropped particles. Notifications are emitted only after a complete state transition has committed.
- Reentrancy protection during callbacks and provider submission.
- Stable draw-list access through the existing particle renderer contract.
- A scheduler adapter for `HyrSystemCallback` in the system graph.
- An optional host draw-provider ABI. It is unattached and disabled by default; enabling it is an explicit caller action.

## Event and callback behavior

`HyrVfxEventCallback` receives immutable event records. A call to `hyr_vfx_step(system, N)` aggregates emitted/expired/dropped counts over the committed N-tick batch and sends no more than one event per emitter and event kind for that batch. Callback delivery is synchronous and ordered by emitter slot, then expiration, then dropped-capacity receipt. A callback must not mutate the same VFX system while it is being dispatched; mutating API calls return `HYR_VFX_INVALID`.

The scheduler adapter expects its scheduler tick to equal the current VFX tick before advancing one step. This keeps ownership explicit and makes tick-order mismatches visible.

## Open extension / passive provider policy

The OPE-N / Passife OPEN working labels are represented by `HyrVfxProviderDesc`. The provider contract is versioned and accepts an immutable sorted draw-list snapshot. A provider is never discovered, loaded, started or enabled automatically. The host must explicitly attach it and explicitly enable it. A provider is a presentation sink only; it cannot become the authority for simulation state.

This is a provider seam, not a production Vulkan, Direct3D, Metal, WebGPU or OpenGL renderer. The current proven path remains the CPU reference rendering and draw-list contract.

## Mapping of the requested work labels

The labels below are kept verbatim as feature/workstream names; no unsupported acronym expansions are implied.

| Requested label | Concrete engineering boundary |
|---|---|
| `ope-n` | Versioned open extension/provider ABI; opt-in attach and enable |
| `j-callback` | Typed VFX event callback with commit-before-notify and reentrancy guard |
| `j-novell` | Reaper-owned narrative/visual-novel cue adapter that triggers HYR VFX without moving story rules into the engine |
| `KLINI` | Validation, capacity, overflow, determinism and CI quality gates |
| `Next-gen Actual` | Implemented C17 behavior, bounded hot path and reproducible regression tests |
| `New Modern Beast` | High-effect-count limits and measurable drop accounting, not an unmeasured performance claim |
| `CodeHH` | Public C header, usage contract, integration example and testable callback surface |
| `UI / UX / GUI` | VFX controls and live particle diagnostics in HopeYouRise Studio |
| `SAAS` | Versioned preset/manifest and service-integration contract only; no hosted SaaS is included |
| `Passife OPEN` | Provider inactive by default, no auto-load, no network access and explicit host opt-in |

## Preset and SaaS boundary

A service may store and distribute versioned emitter presets, but the engine consumes validated configuration supplied by its host. Authentication, accounts, billing, hosted storage, multiplayer transport, remote execution and telemetry are outside this change. Do not present a local manifest contract as a deployed SaaS product.

## Determinism and serialization

VFX uses deterministic seeded random streams and fixed ticks. It is a presentation state, not part of `HyrWorld` state hashing or authoritative gameplay simulation. A game that needs replay-stable effects should regenerate them from deterministic gameplay/narrative event receipts. Scene serialization does not silently persist callback pointers, providers or runtime emitter state.

## Resource and failure rules

- Particle pool: `HYR_PARTICLE_MAX_CAPACITY` entries.
- Emitter slots: `HYR_VFX_MAX_EMITTERS` entries.
- Per-emitter per-tick emission: `HYR_VFX_MAX_EMIT_PER_TICK`.
- Tick batch: at most 4096 ticks per API call.
- Integer overflow, invalid configuration, stale emitter handles, provider rejection and full-pool drops are reported explicitly.
- State updates are staged; failed operations do not publish a partial simulation state.

## JSON preset and SaaS integration boundary

The machine-readable preset contract is [hyr-vfx-preset.v1.schema.json](schemas/hyr-vfx-preset.v1.schema.json). A preset describes validated authored parameters; it is not executable code and contains no provider URL, script, dynamic library name, credential or remote command. The local runtime accepts validated values through its C API. A future service may store and distribute these manifests, but hosted accounts, authentication, billing, storage, networking and telemetry are separate products and are not implemented here.

## Verification

The native regression suite covers deterministic streams, emitter-generation safety, continuous emission, all spawn geometries, callback commit boundaries, callback reentrancy rejection, passive provider opt-in, pool pressure, draw-list sizing and scheduler tick mismatch.
