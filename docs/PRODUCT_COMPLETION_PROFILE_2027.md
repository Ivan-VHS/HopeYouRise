# HopeYouRise — Product Completion Profile (2027)


> **Portfolio baseline:** [Free Toolchain and Product Quality Standard — 2027](https://github.com/Ivan-VHS/Reaper/blob/docs/free-toolchain-standard-2027/docs/FREE_TOOLCHAIN_AND_PRODUCT_QUALITY_2027.md). The shared contract owns default free toolchains, release evidence and common security gates; this profile defines the product-specific implementation.
**Product boundary:** Reusable host-agnostic C17 game-engine runtime (HYR). Keep game-specific rosters, combat rules, levels, campaign assets and balance in consuming games. Audio/DSP/sample/device modules remain in VentuSample, not HYR.

## Approved free stack
- Runtime: strict ISO C17; GCC and Clang/LLVM 23.1.8; MSVC where supported.
- Build: CMake 4.5.2, Ninja and CTest; preserve freestanding/hosted boundary as engine targets expand.
- QA: clang-format, clang-tidy, Cppcheck, ASan/UBSan, Valgrind on supported hosts, libFuzzer/AFL++ for binary formats and input parsers.
- Debugging and performance: GDB/LLDB, QEMU for host integration where relevant, Tracy/RenderDoc only for future qualified graphics providers.
- No runtime dependency on proprietary SDKs, paid model APIs, hosted inference or third-party services.

## Release gates
1. From a clean checkout, configure and build every registered native CMake target, then run the complete CTest suite (runtime, package, physics, replay, rollback, event bus, editor ABI, and platform-host tests available on the target) using strict C17 and warnings enabled.
2. Run ASan/UBSan on CI; add fuzz/property fixtures for scene serialization, BMP import, texture bounds, entity handles and rollback timelines.
3. Prove caller-owned storage and fixed-capacity APIs never allocate secretly or retain borrowed pointers beyond documented lifetimes.
4. Verify fixed-step Q16.16 arithmetic, overflow checks, deterministic state digest and draw-command ordering against golden vectors.
5. Test 2D AABB collision/response and 3D AABB query/contact primitives only within their documented limits.
6. Test scene save/load, version rejection, command-history bounds, sprite animation tick determinism and snapshot/input timeline ordering.
7. Build and run `hyr-minimal-game` through both CMake/CTest and the Zig build. The sample must use only public headers and verify world/entity setup, one fixed tick, draw-list generation, CPU reference rendering and state hashing; window/input/presentation remain host-owned and audio remains outside HYR.
8. Keep the CMake and Zig source/test inventories aligned. CI must record format, complete native build/test, editor ABI and platform-host results for the exact same source SHA.
9. Keep 2.5D/3D integration, full rigid-body physics, skeletal animation, GPU rendering, complete editor UI and online rollback labeled partial until end-to-end implemented and tested.
10. Publish static library headers, license notices, API/version metadata and checksummed release archive; include at least one clean consumer integration test.

## Acceptance evidence
Attach exact compiler/build versions, test/sanitizer output, golden-vector hashes, API compatibility result and package digest. Do not treat a code catalog, roadmap or workflow definition as evidence that the corresponding runtime feature is finished.
