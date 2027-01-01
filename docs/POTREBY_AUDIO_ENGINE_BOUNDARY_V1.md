# Potreby audio / HopeYouRise engine boundary v1

HopeYouRise remains a reusable, deterministic game engine. Potreby owns its
screen and arena presentation, and the trusted host owns external media
playback. VentuSample remains the specialist owner for audio authoring, DSP,
asset validation and mastering.

## Explicit non-goals for HopeYouRise

The Potreby soundtrack does not add any of the following to HYR:

- MP3 decoding or a codec stack;
- a mixer, sample player, DSP graph or audio callback;
- sound-device discovery, negotiation or access;
- an audio thread or a second wall-clock/tick source;
- implicit filesystem access or process launch.

A consuming game may carry an immutable soundtrack manifest and a theme ID.
The game host resolves the media asset and invokes its external playback
provider. This is outside the HYR simulation and presentation ABI.

## Deterministic isolation

Audio playback is not authoritative state. Pausing or failing the soundtrack
must not advance, stall or retime the HYR world, mutate a generation-bound
snapshot, alter an animation frame, change a replay envelope or change a
combat result. The game may degrade to silence without changing gameplay.

## Ownership map

- Potreby: scene-to-theme routing, user mute, match-pause behavior and fallback UI.
- VentuSample: source provenance, offline audio analysis, DSP/mastering and asset receipts.
- DAK: user-space platform output services.
- HopeYouRise: no audio subsystem; keep the engine contract free of device and codec APIs.

This is an integration boundary, not evidence that a native HYR audio API
exists or should be implemented.