# Reaper integration

Reaper is the language/toolchain and deterministic game-policy layer around HYR. It validates commands, gameplay semantics, presentation intent, resource descriptors and host request envelopes. It is not a substitute for the native runtime or a trusted platform provider.

## Imported source layout

The repository contains selected Reaper source snapshots under integrations/reaper/:

- stdlib/game_engine.rpr — bounded command and identity policy;
- stdlib/hope_you_rise.rpr — deterministic vector/matrix/camera/scene/render-intent contracts;
- stdlib/hope_you_rise_pipeline.rpr and hope_you_rise_delivery.rpr — render/asset/package/replay descriptors;
- stdlib/game_sprite_forge.rpr — bounded sprite-generation/import request policy;
- backend/game_engine_roadmap_100.rpr and game_forge.rpr — staged capability catalog and ownership metadata;
- backend/game_gpu.rpr, game_input_service.rpr and game_physics_solver.rpr — GPU request, focused-input and deterministic 2D OBB policy;
- backend/game_network_stack.rpr, game_crypto_auth.rpr and game_durable_store.rpr — network/authentication/storage request policy;
- applications/hope_you_rise/ — architecture, combat and sprite-presentation policies;
- games/hope_you_rise/ — optional two-player fighter and presentation profile;
- tests/ and examples/ — conformance fixtures and minimal examples.

The source tree preserves the relative layout of the matching Reaper modules so their relative imports remain meaningful. The Reaper interpreter/compiler is not vendored here.

## What a passing policy test means

A Reaper fixture establishes the pure source behavior it exercises. It does not prove that a GPU call occurred, a window opened, a packet was authenticated, a file was durably committed, or a real platform provider exists.

Host code must repeat all relevant bounds, generation, lifecycle, ownership and capability checks. A policy approval is not native authority.

## Run the imported fixtures

From a checkout with the matching Reaper runtime available:

~~~sh
python -m reaper integrations/reaper/tests/game_engine_roadmap_100.rpr
python -m reaper integrations/reaper/tests/hope_you_rise_architecture.rpr
python -m reaper integrations/reaper/tests/hope_you_rise_combat_conformance.rpr
python -m reaper integrations/reaper/tests/hope_you_rise_gameplay_rpr_pack.rpr
~~~

The Python fighter test additionally requires the Reaper Python runtime package:

~~~sh
python -m unittest integrations.reaper.tests.test_hope_you_rise_fighter -v
~~~

These commands are documented entry points; they have not been executed as part of this import. Run them against the exact Reaper revision recorded in provenance/SOURCES.md.
