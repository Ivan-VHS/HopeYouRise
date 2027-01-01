# HopeYouRise roadmap

## Stage 1 — deterministic core and editor connection
- [x] Standalone bounded C17 runtime and CPU reference renderer foundations
- [x] Scene save/load, transform edit history, animation and rollback primitives
- [x] Versioned editor-facing C ABI and focused native test
- [x] C# / Avalonia editor shell connected to the native library at source level
- [ ] Exact-commit CMake/CTest/ASan/UBSan result
- [ ] Exact-commit .NET 10 / Avalonia build and native-library load smoke test

## Stage 2 — authoring workflow
- [x] Versioned 3D scene document with hierarchy, transforms, PBR material values and mesh/camera/light/rigid-body authoring descriptors
- [x] Native Studio ABI and Avalonia 3D entity/component/material inspector with dedicated scene save/load
- [x] Separate bounded 3D undo/redo history, isolated from 2D scene history
- [ ] 3D viewport, camera navigation, picking, transform gizmos and material preview
- [x] Native-backed camera, light and rigid-body property editors with staged component validation
- [ ] Component schema registry, per-version migrations and property metadata for custom/game-defined components
- [ ] Asset browser, import queue, metadata editor and thumbnail cache
- [ ] Prefab/variant workflow and transactional scene hot reload
- [ ] Reaper source editor, diagnostics, debugger and game-policy preview
- [ ] Animation timeline, clip/event authoring and deterministic replay UI

## Stage 3 — qualified rendering
- [x] Versioned Vulkan/WebGPU provider ABI, portable frame packet validation and device lifecycle contract
- [ ] Actual Vulkan provider with swapchain, resource lifetime, shader compilation and presentation
- [ ] Actual WebGPU provider with adapter/device/surface, resource binding and presentation
- [ ] One actual hardware provider, selected by measured target support
- [ ] GPU resource lifetime, resize, device-loss and recovery paths
- [ ] Shader compilation/reflection, material editor and render graph
- [ ] 2.5D depth/lighting path and complete 3D scene/camera/material workflow
- [ ] Performance captures and p50/p95/p99 frame-time gates

## Stage 4 — world and content systems
- [x] Bounded Jolt 5.6.0 live-state snapshot/restore with world identity, topology guard and CRC
- [ ] Durable physics save/load with HYR-owned body/joint descriptors and fresh-world reconstruction
- [ ] Complete 3D broadphase/narrowphase, contacts, constraints and CCD
- [ ] Navigation, particles, skeletal animation and animation blending
- [ ] KTX2/glTF import, bounded package manifests and chunk streaming
- [ ] Procedural content and deterministic seed/version pipeline
- [ ] Localization, accessibility, input mapping and packaging

## Stage 5 — portfolio-connected production
- [x] Session-scoped multiplayer datagram envelope with CRC, acknowledgement bits and a bounded replay window
- [x] Linux host-owned nonblocking IPv4 UDP adapter with loopback regression tests
- [ ] Windows/macOS and IPv6 UDP providers, authenticated encryption, reliable channels, congestion control and reconnect
- [ ] Authoritative session service, matchmaking, lag compensation and coordinated rollback
- [ ] Reaper gameplay and toolchain integration
- [ ] Duck host/session/input/window/surface integration
- [ ] VentuSample semantic audio-cue to asset/render workflow
- [ ] Authenticated network transport and production rollback coordinator
- [ ] Release matrix, offline packaging and clean-machine install evidence

Audio DSP and mixing remain owned by VentuSample; HYR does not grow a competing audio engine.
