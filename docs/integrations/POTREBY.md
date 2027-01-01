# Potreby integration profile

Potreby is a separate fighting-game project and a consumer of selected HYR technology. It is not a HYR engine module and is not another name for HopeYouRise.

## Authority model

Potreby owns the authoritative match state: fighter state, move phase, hit/hurt/push geometry, contact adjudication, damage, stun, rounds, AI decisions and replay. HYR may provide a fixed-step/presentation projection when the integration profile explicitly selects that mode.

When Potreby owns the world:

- do not create a second mutable HYR world for the same match;
- publish a generation-bound read-only snapshot after the authoritative Potreby tick;
- let HYR/Reaper build presentation intent from that snapshot;
- treat HYR collision pairs as debug/broad-phase candidates only;
- send AI recommendations back through Potreby's ordinary input/command path;
- preserve Potreby's replay and deterministic state as the match authority.

## Existing upstream reference points

The Duck repository documents and contains a bounded Potreby/HYR adapter. The Potreby repository contains its own game-specific systems and remains the correct owner for those files:

- [Potreby repository](https://github.com/Ivan-VHS/Potreby)
- [Potreby combat engine v1](https://github.com/Ivan-VHS/Potreby/tree/main/02-Current-Source/v0.4.0)
- [Duck game engine / HYR integration map](https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_GAME_ENGINE_AND_HYR_INTEGRATION_MAP_V1.md)
- [Potreby HYR source project in Duck](https://github.com/Ivan-VHS/DAK/tree/main/projects/potreby)

This repository deliberately does not import Potreby's roster, authored moves, arenas, balance tables or game-specific runtime. A consumer adapter should be added only against a versioned public HYR snapshot/presentation contract and with an explicit compatible license.


## Potreby version compatibility guard

Potreby's existing integration notes pin a vendor snapshot from Reaper revision dbb58c87842de138f8ffad817e0806491649899b. This repository imports the standalone C17 runtime snapshot from Reaper revision f1dd48377460c7ea7e2ebce82288191e0d8aec23. These source revisions are not assumed ABI-compatible. Keep the Potreby adapter and its vendor snapshot pinned until a public-header/API diff and Potreby replay/conformance tests qualify an upgrade.
