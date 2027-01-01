<!-- Imported from the ChatGPT Library on 2027-01-01. Preserved as source material; see docs/archive/README.md for maturity and scope notes. -->

# HopeYouRise Fighter v1 — source bundle

This folder contains the complete HopeYouRise-specific Reaper source slice currently committed on the feature branch.

## Files

- `games/hope_you_rise/fighter_core.rpr` — deterministic fighting-game rules: move validation and startup/active/recovery windows, cancel rules, guard coverage, combo scaling, facing-aware AABB hit/hurt boxes, hit/block/miss resolution, meter validation/payment, input buffer, stage bounds and round outcome.
- `games/hope_you_rise/presentation.rpr` — 16:9 pixel-art presentation contract: 640×360 logical canvas, exact integer scaling, palette, five stage layers, HUD layout, animation states and combat feedback profile.
- `tests/test_hope_you_rise_fighter.py` — tree-walk and VM conformance test for the fighter and presentation contracts.
- `conformance/hope-you-rise-fighter.v1.json` — standalone shared-conformance fixture.

## Integration snapshot

- GitHub repository: https://github.com/Ivan-VHS/Reaper
- Pull request: https://github.com/Ivan-VHS/Reaper/pull/916
- Branch: `feature/hope-you-rise-fighter-v1`
- The repository's Game Forge catalog registers this as `RPR-GF-025` / `game.combat.rules`.

## Runtime boundary

This is the Reaper-owned deterministic combat and presentation-policy slice. It is not a native renderer or a complete playable game build. Native controller sampling, physics execution, animation playback, GPU rendering, audio and rollback networking remain separate backend integration work.

Run the focused test from the Reaper repository root:

```sh
python -m unittest tests.test_hope_you_rise_fighter -v
```