# Source provenance and consolidation record

## Primary code source

- Repository: https://github.com/Ivan-VHS/Reaper
- Branch: main
- Commit inspected for the import: f1dd48377460c7ea7e2ebce82288191e0d8aec23
- License: Apache License 2.0, copied to the repository root.
- Imported source family: standalone C17 HYR runtime under Reaper/hyr, selected Reaper standard-library/policy modules, HopeYouRise application policy, gameplay profile, tests and examples.
- Historical documents archived: HYR_ENGINE_V1.md and HYR_ENGINE_V2.md. Current feature maturity is defined by code and docs/IMPLEMENTATION_STATUS.md.

The runtime files in engine/hyr/ are direct source snapshots. Their source path is preserved as the suffix after Reaper/ in the inspected main commit. The original source blob hashes were captured during transfer.

## Repository material inspected but not vendored

- Duck OS repository: https://github.com/Ivan-VHS/DAK
  - inspected docs include DAK_GAME_ENGINE_AND_HYR_INTEGRATION_MAP_V1.md, DAK_GAME_ENGINE_CORE_V1.md and HYR_USER_SPACE_INTEGRATION_V1.md;
  - inspected API/code includes include/dak/hyr/host.h, include/dak/hyr/engine_adapter.h and native/services/hyr_host/*;
  - no Duck implementation files were copied because the Duck repository's current LICENSE says no general open-source or other reuse permission has been granted. Exact source links and integration requirements are in docs/integrations/DUCK_OS.md.
- Potreby repository: https://github.com/Ivan-VHS/Potreby
  - inspected as a separate fighting-game consumer; game-specific combat, AI, roster, content and balance remain upstream in Potreby.
- DuckBridge / Illidia design references:
  - inspected user-provided DuckBridge architecture and launcher notes;
  - summarized only as a separate launch/compatibility concern in docs/COMPATIBILITY_AND_LAUNCH.md.

## User-provided design materials consolidated

- Game_Engine_2D_25D_3D_Zero_To_100.docx — common deterministic core and staged 2D/2.5D/3D architecture.
- Вставленный текст(20261219-051748).txt and Вставленный текст(20261219-105734).txt — real-time fighter timing, combat geometry, AI, replay, test and performance research. Audio-related portions are intentionally out of scope here.
- Additional game architecture and Potreby reorganization notes — ownership, module boundaries and staged implementation guidance.
- DuckBridge / Illidia architecture notes — launcher/compatibility boundary, not engine code.

## Exclusions

- No HYR audio mixer, DSP profile, audio codec, audio-device callback, audio host bridge or audio-only test/source was imported.
- No code from the Duck OS repository was redistributed.
- No Potreby game content or proprietary third-party assets were copied.
- No external game engine or compatibility runtime was vendored.

## Status semantics

The source tree is a consolidation snapshot, not a claim that upstream CI was green on the target commit. The target CMake test wiring and CI workflow are new and must run before this import is marked verified.


## Potreby version compatibility guard

Potreby's existing integration notes pin a vendor snapshot from Reaper revision dbb58c87842de138f8ffad817e0806491649899b. This repository imports the standalone C17 runtime snapshot from Reaper revision f1dd48377460c7ea7e2ebce82288191e0d8aec23. These source revisions are not assumed ABI-compatible. Keep the Potreby adapter and its vendor snapshot pinned until a public-header/API diff and Potreby replay/conformance tests qualify an upgrade.
