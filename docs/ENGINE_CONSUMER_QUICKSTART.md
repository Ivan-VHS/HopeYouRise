# Building a game with HopeYouRise

HopeYouRise is a reusable C17 runtime. A consuming game links the library and uses the public headers under `engine/hyr/include/hyr`; it does not copy engine implementation files into its own gameplay layer.

## Minimal end-to-end path

The [minimal consumer](../engine/hyr/examples/minimal_game/main.c) demonstrates a complete vertical slice without relying on editor internals:

1. Initialize a world and create a generation-qualified entity.
2. Set a Q16.16 transform, velocity and sprite.
3. Advance the fixed-step simulation with host-supplied elapsed time.
4. Build a renderer-neutral draw list.
5. Render to a caller-owned ARGB8888 pixel surface.
6. Compute a deterministic state digest.

Build and verify:

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
./build/hyr/hyr-minimal-game
```

The example is also part of the Zig build: `zig build` compiles it and `zig build test` runs it together with the native C17 contracts.

## Ownership rules

- The game owns roster, levels, progression, combat rules, content and balance.
- HYR owns only the simulation world that the game explicitly delegates to it. Never keep two competing mutable authorities for one scene.
- The platform host owns the clock, window, input polling, graphics surface, device access and presentation.
- The host owns pixel/asset buffers passed into HYR and must respect each API's documented lifetime.
- Audio production and DSP remain external; HYR emits semantic events and does not open audio devices or mix samples.
- Reaper can provide game-domain policy, but it does not replace native renderer, physics or host providers.

## Determinism and integration

Drive gameplay through integer simulation ticks. Submit normalized input at a documented tick boundary, record the input timeline, and compare state hashes across deterministic runs. Treat a state hash as a divergence signal, not as a security signature.

For event delivery, publish bounded, pointer-free records in nondecreasing tick order. Drain through a tick into a caller-owned buffer. Drains are all-or-nothing; output buffers must not alias the bus or the required-count output. Clearing queued events does not reset sequence IDs or the timeline watermark; initialize a new bus for a new independent event timeline.

## Backend maturity

The CPU renderer is the reference path. It is not a production GPU backend. Do not enable Vulkan, Direct3D 12, Metal or WebGPU presentation based only on render descriptors; a provider needs device/surface lifecycle, resize/loss recovery, synchronization, resource lifetime tests and frame-capture evidence. Likewise, the optional Jolt path must be built and tested separately before its 3D physics scope is advertised.
