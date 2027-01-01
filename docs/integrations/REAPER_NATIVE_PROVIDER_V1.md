# HopeYouRise native provider for Reaper

## Build artifact and registration contract

The HYR C17 engine exports rpr_hope_you_rise_provider_v1 from the hyr_reaper_provider shared library. The initializer uses the public Reaper Portfolio Provider ABI v1 and fills a ReaperEcosystemProviderDescriptorV1. Its callback context is provided by the Reaper host and contains host-owned HyrWorld storage plus optional caller-owned rollback storage.

The peer SDK snapshot is src/integrations/reaper/include/reaper/ecosystem_provider.h, pinned to Reaper provider ABI v1 revision 764e55abb147e83352ce6a65842901ffb89008c1. HYR deliberately does not vendor Reaper's internal ecosystem_provider_host.h or platform_runtime.h.

Build and test from the repository root:

~~~sh
cmake -S src/engine/hyr -B build/hyr -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

The build creates hyr_reaper_provider and runs hyr-reaper-provider in the engine test suite. The shared library is installed under lib/reaper/providers.

## Operations exposed by the callback

Every request is a bounded, versioned native command. The callback does not accept arbitrary pointers in its payload.

| Operation | Native HYR implementation |
|---|---|
| engine.world.create | hyr_world_init |
| engine.simulation.step | hyr_advance |
| engine.world.state_hash | hyr_world_state_hash |
| engine.collision.query | hyr_collide_aabb |
| engine.render.commands | hyr_build_draw_list |
| engine.rollback.capture | hyr_rollback_capture |
| engine.rollback.restore | hyr_rollback_restore + restored world hash |

Simulation requests are limited to 64 steps and 250 ms elapsed time per call. Draw and collision responses report the required item count when the caller's output buffer is too small; they do not silently truncate the result. The engine's own HyrStatus is returned as a domain status in the response payload.

## Ownership and concurrency

The Reaper host owns the world memory and optional rollback-entry array. HYR does not retain external input/output buffers, open files, access devices, create windows, call the network or run real-time callbacks. Texture pixel buffers referenced by rollback snapshots must remain alive and immutable for the required snapshot lifetime.

The adapter is stateful and not reentrant for a given HyrWorld. The host must serialize all commands targeting the same context. This is not a lock-free simulation API.

## Maturity

The callback and its CMake target are implemented in this repository branch and covered by a native conformance test. It is not yet registered in a running Reaper process: Reaper still needs a module-load/initializer host that verifies the artifact and calls rpr_ecosystem_provider_register. Until that loader and the Reaper↔HYR pair test pass, the provider remains implementation_available, not registered or verified.

The provider is trusted in-process native code. The ABI is not a sandbox; untrusted game/content data must not be turned into a provider module.
