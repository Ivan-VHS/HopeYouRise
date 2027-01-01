# Potreby — separate reference game consumer

Potreby is an independent 2D fighting-game project that demonstrates how a consuming game can own its combat state, move data, replay format and presentation while using shared engine/host facilities.

It is deliberately outside the HopeYouRise engine core. Characters, arenas, moves, campaign and balance are game-owned data. HYR must not absorb or dictate these rules.

## Included slice

This import contains the portable C++20 combat simulation, presentation model, replay reader/writer, native regression tests, selected game data, and architecture/integration documentation from Potreby.

## Build

~~~sh
cmake -S games/potreby -B build/potreby -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
~~~

## Integration principle

Potreby can either own its authoritative match simulation and provide a read-only presentation snapshot to HYR, or use HYR as the authoritative world substrate. It must not run two competing mutable worlds. Reaper owns deterministic game-policy contracts; the game remains the owner of game-domain state and content.

See docs/HYR_INTEGRATION_V1.md, docs/ARCHITECTURE.md and docs/ROADMAP.md.
