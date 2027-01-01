# Rift Warden — HopeYouRise engine bridge contract v1

**Status:** integration design and acceptance contract; the DAK C11 simulation remains the only authoritative combat runtime.

## Ownership boundary

- **DAK** owns `DakFusionState`, the 60 Hz authoritative step, orbital movement, tether charge, Solid/Echo phase, Warden telegraphs, damage and the six-seal win condition.
- **HopeYouRise (HYR)** remains the reusable C17 engine. It may provide a presentation/asset adapter, deterministic replay envelope or a future renderer bridge; it must not run a second copy of the Rift Warden combat rules.
- **VentuSample** owns decoded PCM playback and audio voices. The desktop host owns the audio device.
- Game-specific characters, arenas and campaign data remain in DAK.

## State mapping

| DAK field | HYR-facing meaning | Rule |
|---|---|---|
| `tick_index` | simulation frame | preserve the exact 60 Hz integer tick |
| `orbit_angle_q16`, `orbit_radius_q16` | player orbit transform | render-only projection; do not recompute combat |
| `orbit_speed_q16`, `charge`, `heat` | tether/impulse presentation | preserve signed speed and bounded 0..1000 resources |
| `phase_layer`, `boss_phase` | Solid/Echo resonance | values are discrete 0/1 states, not color-only labels |
| `shield_ticks`, `ghost_ticks` | defensive effect lifetimes | expire on DAK ticks, not render frames |
| `boss_hp`, `outcome` | six-seal encounter state | one remaining HP unit equals one intact seal |

The ABI is `DAK_FUSION_ABI_VERSION=1`; `DakFusionInput` remains one press/held sample with `dt_ticks == 1`. Do not change structure layout or tick policy in a renderer adapter.

## Shared presentation event vocabulary

- `warden.telegraph` — next deterministic strike window is approaching.
- `player.tether_charge` / `player.tether_release` — the single physical action stores and releases orbital impulse.
- `player.phase_shift` — beat pulse changes Solid/Echo.
- `player.resonant_shield` — defensive window begins or expires.
- `warden.seal_broken` — exactly one of six seals is removed.
- `player.hull_damaged` / `player.overheat` — failure feedback.
- `warden.defeated` — emitted only after the sixth seal is broken.

These are presentation notifications derived from authoritative state transitions; they are not commands that mutate HYR combat state.

## Adapter acceptance criteria

1. Replay the same seed and input stream and compare DAK state digests before and after the bridge.
2. Prove one and only one simulation owner advances each tick.
3. Confirm all state values are copied with explicit width/sign handling; no float-to-fixed-point round trip may affect combat.
4. Keep snapshots and replay inputs deterministic; do not serialize pointers, renderer handles or audio-device state.
5. Test 36-tick Warden strike cadence, 48-tick beat phase, 96-tick boss phase, six successful seals and invalid ABI rejection.
6. If an HYR renderer is enabled, compare the render-only result against the DAK host at the same tick.

## Current limitation

This file defines the integration boundary; it does not claim that a HYR adapter has been linked into DAK. Until the above parity tests pass, the DAK C11 fusion core remains authoritative and HopeYouRise remains an optional future consumer.
