# Real-time fighting-game profile

This is an optional game profile over HYR, not a mandatory engine subsystem. A consuming game owns combat rules, move data, character state, hit confirmation, damage, rounds and balance.

## Simulation profile

- Use one authoritative fixed-tick clock (commonly 60 Hz for this profile).
- Normalize physical inputs before simulation and maintain a short tick-indexed input buffer.
- Represent moves as data-driven timelines with explicit startup, active and recovery windows.
- Define cancel windows, hitstop, hitstun, blockstun, pushback and resource costs as bounded integer values.
- Make state transitions tick-based; do not key combat decisions to render frames.

## Geometry and hit confirmation

Keep three independent geometric roles:

- **Pushbox:** physical separation and character-body interaction.
- **Hurtbox:** regions that may receive a confirmed attack.
- **Hitbox:** active attack geometry for the move's active ticks.

The engine's broad-phase AABB pair list is only a candidate set. It must never apply damage. A trusted narrow-phase/game-domain step must confirm the contact against active frames, invulnerability, parry, guard, team/owner identity and stale entity generations before emitting a versioned contact receipt.

Damage and round state remain owned by the game. Presentation may consume confirmed events but may not invent combat outcomes.

## Move schema guidance

A move record should carry stable ID, duration, startup/active/recovery ticks, damage, stun, chip, meter cost/gain, hitstop, pushback, cancel window and allowed cancel classes. Every hitbox has a tick interval, shape, local offset, dimensions and a stable hitbox ID. Reject overlapping or out-of-range intervals unless the move schema explicitly permits them.

## Input and state machines

- Preserve ordered inputs with per-device generation and sequence.
- Set buffer depth per game profile (typically a small number of simulation ticks).
- Consume commands FIFO and define exactly when buffers clear or survive transitions.
- Make simultaneous-direction/SOCD rules part of the input profile.
- Keep action admission in deterministic game policy; the host only supplies normalized input.

## Optional opponent AI

A game may compose bounded perception, utility scoring and shallow behavior execution:

1. Perception reads only information the game permits that opponent to know.
2. Evaluation scores legal actions using tunable, deterministic integer weights.
3. Execution submits the chosen command through the same normal input/admission path as a player.
4. Seeded tie-breaking is replayable; compute budgets and perception cadence are explicit.

AI profiles may express different aggression, range preference, defense and retreat thresholds without forking the engine.

## Presentation and directing

A game may add a director state machine (neutral, tension, climax, aftermath, transition), group-aware camera framing, hitstop-aware animation playback, procedural camera impulse and deterministic event-timed VFX. These features are presentation policy; they must not modify authoritative combat results.

## Turn-based and simultaneous-resolution variant

The research blueprint also describes a separate turn-phase model: turn start, initiative, planning, reveal, movement/attack/status/environment resolution, cleanup and turn end. This is an optional game architecture, not part of the real-time HYR clock. If used, action costs and interrupt priority are integer contracts; state snapshots are taken at explicit phase boundaries; simultaneous-looking effects are collected and committed atomically.

## Replay and testing

Maintain small replay passports for neutral, hit-confirm, block, parry, simultaneous trade, hitstop, rollback correction, corner interaction and round-end cases. Verify state hashes in headless runs and keep golden replay changes reviewable.

## Audio boundary

Combat may emit stable semantic cue IDs such as confirmed-hit or round-result. The game routes those IDs to an external audio provider. This profile does not add an audio mixer, DSP graph, audio-device callback, sample-bank manager or audio codec to HYR.
