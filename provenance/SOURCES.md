# Source provenance

Imported files are pinned to the default-branch snapshots observed on 2027-01-01. Commit IDs are recorded below so that later upstream changes do not silently alter this repository's source baseline.

| Upstream repository | Revision | Reuse status | Included role |
|---|---|---|---|
| Ivan-VHS/Reaper | 25f51cd78f49012757c7853a8b16650b217dedf9 | Apache-2.0 | HYR C17 engine source, tests, Reaper policy contracts and architecture docs |
| Ivan-VHS/Potreby | bb735ae4adf36077a84496e71adf9ac81f506844f252392091036f2d95e43e78 | Apache-2.0 | Separate consuming game source, tests, data and docs |
| Ivan-VHS/Pytyliki | e3d17b369d8d321e6956fcddd4c990b19d3c30b1 | MIT | Native HYR validation leaf and 2D physics module |
| Ivan-VHS/OPlague | c7339b8f3e38e9d2b306a5225533947a0401e2c5 | Apache-2.0 | Read-only device/GPU evidence and audit tooling |
| Ivan-VHS/Kaskad | c651ba3ec193bbf7eeb9fed403137c3822a76a05 | Apache-2.0 | Numerical oracle/conformance role; local fixtures and checks authored here |
| Ivan-VHS/SAM | 16a23629bbcc974906afd02114321a84985d498c532eee356372f6a59b118226 | Apache-2.0 | Merge/provenance audit and release-evidence workflow role |
| Ivan-VHS/Kungen | 28c2b9766df4e3e90aeb846ad9febcc9627e31032fbc780544c2d0294329a9b3 | Apache-2.0 | Martial-motion vocabulary and authored motion-profile adapter |
| Ivan-VHS/DIND | ff3e5bce63172cc18d951502f047ccd621ab0ea085dd2c1b52c369fb79186c33 | No LICENSE found | Interface-only: motion/animation export contract; no DIND source copied |
| Ivan-VHS/Noi | bed77f7dc3d0ef36ea373b8ac15a3a61e71126c39e9570a606d455f3cf781eb6 | MIT | Visual-review/asset-inspection contract |
| Ivan-VHS/Builder-UPT | 18e05fca816cebac6940f9e0ba7517f6bb215c5150cd7de4ae01d5785d408b10 | MIT | Reproducible engine/game build-plan integration |
| Ivan-VHS/VentuSample | 05d40ed1c168d0c08b074cf3732e3dceb8004705 | Apache-2.0 | External audio authoring/DSP ownership and asset handoff |
| Ivan-VHS/DAK | 096f32215394b7eb18ee1b68d48175f08cc203e0 | No reuse license granted | Host contract references only; no DAK source copied |
| Ivan-VHS/HopeYouRise | target repository | target | Canonical destination repository |

## File-level mapping

- HYR C17 source: engine/hyr/ ← Reaper/hyr/.
- Reaper engine/game contracts: integrations/reaper/ ← Reaper/stdlib/, Reaper/applications/hope_you_rise/, Reaper/games/hope_you_rise/.
- Potreby consumer: games/potreby/ ← Potreby/.
- Pytyliki boundary: integrations/pytyliki/ ← Pytyliki/modules/physics2d/ and Pytyliki/src/hope_you_rise_native.*.
- OPlague device evidence: integrations/oplague/ ← OPlague/docs/, schemas/, tools/ and tests/.
- ChatGPT Library material: docs/archive/chatgpt-library/ and docs/research/.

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
