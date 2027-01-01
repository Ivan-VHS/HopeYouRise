# Minimal HopeYouRise consumer

This executable is intentionally a game-shaped consumer, not an engine test that reaches into private implementation details. It uses only the installed public C17 header.

It demonstrates:
- creating a world and generation-qualified entity handle;
- configuring a transform, velocity and sprite;
- advancing exactly one fixed simulation tick;
- building a renderer-neutral draw list;
- rendering into a caller-owned ARGB8888 surface;
- producing a deterministic world-state digest.

Build and run from the repository root:

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
./build/hyr/hyr-minimal-game
```

The example owns its pixel buffer and supplies elapsed time. A real platform host must supply its own clock, window/surface, normalized input and presentation. Audio and game-domain rules remain in their owning products.
