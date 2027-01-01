# HopeYouRise Engine — Portfolio Task Integration

## Runtime ownership

HopeYouRise Engine (HYR) contributes reusable engine capabilities through its bounded C17 runtime. For each portfolio task, inspect the active implementation and choose a real engine seam rather than inventing a game-specific feature.

| Area | HYR participation |
|---|---|
| Simulation | Deterministic fixed-step simulation, world/entity lifecycle, state hashing and replay/rollback primitives. |
| Rendering | Stable draw commands and the CPU reference renderer; hardware renderer claims require a qualified backend and target evidence. |
| Assets and scenes | Bounded texture registration/import, scene serialization and edit-command history where supported by current code. |
| Native integration | C17 public contracts, bounded memory ownership and focused native tests. |
| Game policy | Reaper owns game-domain policy contracts; HYR consumes explicit validated inputs. |
| Host services | Duck host integration supplies clock/input/session/window/surface/device providers through explicit user-space adapters. |
| Game content | Consuming games own characters, roster, rules, levels, assets, campaigns and balance. |
| Audio | Audio production and assets stay outside HYR; VentuSample or another explicitly qualified provider owns them. |

## Per-task acceptance

A HYR contribution must identify the owning runtime component, the relevant public contract, the changed test or fixture, the bounded-resource/failure behavior and the exact build/test evidence. A descriptor, roadmap row, mock provider or reference algorithm must not be described as a production backend.

Every task also updates `.portfolio/task.json` with the shared portfolio task ID, local deliverables and verification record. The global 13-repository work order remains owned by Reaper.
