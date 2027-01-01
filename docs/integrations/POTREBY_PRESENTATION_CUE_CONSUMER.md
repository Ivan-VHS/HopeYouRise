# Potreby presentation-cue consumer contract

HopeYouRise remains a reusable deterministic C17 game engine. This integration contribution defines an application-facing event handoff for a game that wishes to play voice cues; it does not add an audio device, mixer, sample bank, codec or playback module to HYR.

## Engine boundary

The simulation may publish typed presentation events with stable sequence IDs. The consuming game maps those events to its own media resources and output provider. The consumer may mute, rate-limit, coalesce or drop presentation events, but it must not mutate the world, consume simulation random numbers or stall the fixed-step update.

## Potreby mapping

Potreby maps selected events to short spoken cues: sampled hits, counters, guard breaks, signature/ultimate activations and round completion. Its application owns the voice assets and chooses a lower or higher pitch profile for each player slot. The asset labels do not identify fighter gender.

## Contract invariants

- Event sequence derives from the simulation event stream.
- Audio resource lookup and playback stay outside the engine.
- Output placement is chosen by the application; Potreby's supplied bank uses centred dual mono.
- A disabled or unavailable presentation provider is a silent no-op.
- A replay remains determined by simulation inputs and state, not by which voice phrase was played.
