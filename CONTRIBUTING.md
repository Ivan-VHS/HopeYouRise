# Contributing

## Product boundary

HopeYouRise is an engine. Keep game-specific rosters, moves, campaigns, arenas and authored content in separate consuming game directories.

## Implementation rules

- Preserve one authoritative mutable simulation world per session.
- Keep simulation deterministic and fixed-step; rendering cadence must not change gameplay results.
- Prefer bounded caller-owned buffers in real-time paths.
- Version cross-project ABIs and data schemas.
- Revalidate native inputs even when Reaper policy has accepted them.
- Keep OS/device effects behind explicit host/provider interfaces.
- Do not add an embedded audio engine or DSP stack to HYR; use the VentuSample handoff.
- Preserve source licenses and update the provenance manifest whenever an upstream artifact is imported.

## Required evidence

Every new capability needs implementation, positive/negative/boundary tests, documented failure behavior, an owner and reproducible local commands. Update docs/ROADMAP.md only when that evidence exists.

Run the full local gate:

~~~sh
python tools/validate_consolidation.py
python -m unittest tests.test_numeric_fixtures -v
cmake -S . -B build -DHYR_ENABLE_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake -S games/potreby -B build-potreby -DBUILD_TESTING=ON
cmake --build build-potreby --parallel
ctest --test-dir build-potreby --output-on-failure
~~~
