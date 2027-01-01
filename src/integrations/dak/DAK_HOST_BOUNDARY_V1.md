# Duck / DAK host boundary v1

**Role:** operating-system host for HYR.  
**Transfer mode:** integration contract and source references only; DAK's repository states that no reuse license has been granted.

## Host responsibilities

The HYR library consumes explicit host-owned data and callbacks for monotonic time, normalized input, session lifecycle, output surfaces and resource handles. DAK/Duck owns process/session authority, window and display lifecycle, device discovery, input delivery, storage, package installation and host permissions.

HYR must not link private DAK internals, enter the kernel, spawn a game process, open a device or infer a capability from a manifest.

## Snapshot bridge

The public integration reference is DAK's DAK → HopeYouRise Render Snapshot Bridge v1. Its described data flow is a generation-bound read-only projection:

1. DAK owns authoritative simulation state and fixed ticks.
2. A host bridge exports a caller-owned snapshot with world/entity generations.
3. HYR/Reaper validates the snapshot and creates RenderIR.
4. A qualified graphics provider consumes validated render intent.

A snapshot is not permission to access an asset or submit GPU work. If the game chooses HYR-owned world mode instead, it must not also mutate a second DAK ECS for the same match.

## Upstream references

- https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_HOPE_YOU_RISE_BRIDGE_V1.md
- https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_GAME_ENGINE_CORE_V1.md
- https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_GAME_ENGINE_AND_HYR_INTEGRATION_MAP_V1.md
- https://github.com/Ivan-VHS/DAK/blob/main/docs/ILLIDIA.md

## Qualification gate

The host adapter is qualified only after ABI/version tests, stale-generation rejection, capacity/atomicity tests, device-generation checks and an actual host presentation smoke test. The current document is the host contract, not proof of a running Duck desktop/game session.
