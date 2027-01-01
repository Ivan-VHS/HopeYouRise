# HopeYouRise — production engine foundation (2027-01-01)

This increment adds executable foundations for 3D authoring data, renderer providers and multiplayer datagrams. It deliberately does **not** claim that a production Vulkan/WebGPU backend, a complete 3D Studio workflow or a secure online service is finished.

## Delivered in this branch

| Area | Executable evidence | Contract and current boundary |
|---|---|---|
| 3D scene document | `engine/hyr/src/scene3d.c`, `include/hyr/hyr_scene3d.h` | Versioned little-endian `HYR3DS1` format; bounded entities/materials; parent hierarchy; transforms; mesh, camera, light and rigid-body authoring components; PBR material values and opaque texture/mesh asset IDs; CRC32; staged decode and structural validation. |
| 3D scene regression tests | `engine/hyr/tests/test_scene3d.c` | Round-trip, hierarchy, component/material validation, CRC failure and no-partial-mutation checks. |
| Studio 3D authoring bridge and UI | `engine/hyr/include/hyr/hyr_editor_bridge.h`, `src/editor_bridge.c`, `editor/HyrEditor/Native/HyrNative.cs`, `editor/HyrEditor/MainWindow.axaml`, `MainWindow.axaml.cs` | Native C ABI with transactional entity/component/material operations, hierarchy, transform inspector, mesh/camera/light/rigid-body add/remove, PBR material fields and separate `.hyr3dscene` save/load. Managed interop layout is checked against native struct sizes. |
| Renderer provider ABI | `engine/hyr/include/hyr/hyr_render_device.h`, `src/render_device.c` | Vulkan and WebGPU provider identities; ABI/version and capability negotiation; portable vertex/index/material/draw frame packet; packet validation; resize generation; begin/submit/abort/present lifecycle; device-lost state. |
| Renderer lifecycle regression tests | `engine/hyr/tests/test_render_device.c` | A fake provider verifies provider admission, malformed packet rejection, resize, submission abort and device-loss handling. |
| Multiplayer datagram protocol core | `engine/hyr/include/hyr/hyr_net.h`, `src/net.c` | Session/peer-scoped packet envelope; fixed 1,200-byte datagram ceiling; version and type validation; CRC32; sequence numbers with terminal exhaustion instead of unsafe wrap/reuse; 32-packet replay window; acknowledgement and acknowledgement-bit tracking. |
| Linux UDP host adapter | `engine/hyr/include/hyr/hyr_host_net_udp.h`, `src/host_net_udp.c` | Nonblocking IPv4 UDP bind/send/receive; host-owned socket; bounded datagrams; explicit would-block, too-large and buffer-small statuses. |
| Network regression tests | `engine/hyr/tests/test_net.c`, `tests/test_host_net_udp.c` | Protocol framing/replay tests plus loopback UDP send/receive, nonblocking behavior and bounds. |
| Build integration | `engine/hyr/CMakeLists.txt` | New C17 modules and regression tests are part of the normal native build/test targets. |

## Important limits — do not advertise these as complete

### Vulkan and WebGPU

The new renderer code is a **provider ABI and validated submission lifecycle**, not a Vulkan or WebGPU implementation. There is no native provider in this increment. No Vulkan instance/device/swapchain, WebGPU adapter/device/surface, shader compilation or reflection, GPU resource allocator, descriptor binding, synchronization/barriers, texture upload, render graph, actual hardware draw, presentation or device recovery implementation has been integrated.

The host remains responsible for creating the window and surface and granting provider access. A provider must implement the ABI behind the host's capability boundary. Production admission requires at least one real provider and target-hardware evidence before marking the graphics backend available.

### 2.5D and 3D scene workflow

The 3D document format stores authoring data and component descriptors and is now connected to a real Avalonia Studio 3D authoring tab. The editor can create and remove entities, preserve parent/child hierarchy, edit position/quaternion/scale, add/remove mesh/camera/light/rigid-body components, edit PBR base color/metallic/roughness/normal scale and emissive channels, camera projection/exposure, light type/color/intensity/range/spot cones and rigid-body shape/motion/dimensions/mass/friction/restitution/damping, and save/load a separate `.hyr3dscene` archive through the native bridge. The native bridge includes a separate bounded 32-state 3D undo/redo history with monotonic entity IDs. Every mutation is validated on a staged native document before commit.

This is an authoring inspector, not yet a full 3D viewport. The tab intentionally reports that GPU preview is unavailable; there is no 3D scene rendering, mouse picking, transform gizmo, camera navigation, material preview, asset browser, prefab/variant workflow, play-mode isolation or scene hot reload in this increment. Mesh asset IDs remain opaque references until the importer/asset database is connected.

The existing CPU 3D algorithms remain reference primitives; they are not a complete GPU render pipeline. The production 2.5D path still needs depth/parallax composition, camera modes, transparent sorting, lighting/shadow integration and a measured scene-to-frame pipeline. The production 3D path still needs glTF/KTX2 asset admission, mesh GPU upload, material binding, skeletal animation, render graph passes, post-processing and profiling.

### 3D physics serialization

The 3D scene format persists **rigid-body authoring descriptors** (shape, motion kind, dimensions, mass and material response parameters). In addition, the optional Jolt 5.6.0 backend now exposes `hyr_physics3d_state_save/restore` using Jolt's `PhysicsSystem::SaveState/RestoreState` APIs. It writes a bounded `HYRJPS1` envelope with explicit Jolt version, unique in-process world identity, topology generation, body/constraint counts, payload size and CRC32. Restore validates the envelope before touching Jolt and keeps a bounded pre-restore snapshot so a failed Jolt restore can be rolled back.

This is a **same-world live-state snapshot**, not durable cross-process world persistence. It is intentionally rejected on another world instance, after any body/joint topology mutation, or with a different Jolt backend version. The Jolt state recorder does not replace the scene's body/joint descriptors, stable asset/entity IDs or the reconstruction of a world after process restart. Callers must serialize all access to an individual physics world.

Remaining work: add a HYR-owned stable body/entity and joint descriptor registry, persist body shapes/materials/motion settings and joint definitions alongside the live solver state, reconstruct bodies/constraints in deterministic order into a fresh world, and prove restore parity across clean process restarts and supported Jolt upgrades. Never load untrusted Jolt state without validation and explicit resource budgets.

### Multiplayer

The packet codec remains a **transport foundation**, not a complete multiplayer service. A Linux host adapter now provides nonblocking IPv4 UDP bind/send/receive, but it deliberately does not own session policy and is not yet a cross-platform Windows/macOS socket provider. There is no authenticated handshake, AEAD encryption, key rotation, cryptographic anti-replay protection, reliable retransmission/congestion control, fragmentation, NAT traversal, relay, matchmaking, lobby/session service, authoritative server, lag compensation or coordinated rollback.

CRC detects accidental corruption only; it is not cryptographic integrity or identity proof. Peer IDs and session IDs are routing fields until a host authenticates them. The host must bind the peer route to an authenticated session before accepting gameplay traffic. The current acknowledgement bitmap is a receipt primitive, not a reliability protocol by itself. The send sequence is deliberately non-wrapping: after `UINT32_MAX` the codec returns `HYR_NET_SEQUENCE_EXHAUSTED`, and the host must establish a fresh session rather than reusing identifiers under the same session key.

## Production completion gates

1. **Renderer:** implement and qualify one real backend first; then the second. Run API validation layers, RenderDoc captures, resize/minimize/device-loss tests, resource lifetime and synchronization tests, shader compile/reflection tests, image correctness fixtures and frame-time budgets on named hardware.
2. **2.5D/3D pipeline:** connect scene data to a canonical render snapshot; add glTF/KTX2 import with provenance and bounded decoding; material/shader permutation validation; camera, depth, transparency, lighting and shadow passes; deterministic editor-to-runtime round-trip fixtures.
3. **Studio:** connect the 3D document and asset database to a versioned ABI; add component schemas, material/mesh inspectors, viewport picking/gizmos, undoable document commands, safe play-mode isolation, prefab/variant workflows and autosave recovery. UI controls must be backed by executable native state, not mock controls.
4. **Physics:** extend the same-world Jolt 5.6.0 snapshot with durable HYR-owned body/entity and joint descriptors; reconstruct the full topology into a fresh process/world; test body/joint lifecycle, CCD, solver restoration, invalid/corrupt archives, limits, version mismatch and repeatable simulation fixtures.
5. **Multiplayer:** add a host-owned UDP provider; authenticated key exchange and encrypted packets; bounded reliable/unreliable channels, congestion/backpressure, timeout/reconnect and NAT/relay policy; server authority; snapshot/input validation; rollback orchestration and adversarial network tests.
6. **Release evidence:** configure/build/test from clean Linux and Windows checkouts; run ASan/UBSan and format/static-analysis gates; build the .NET editor; run consumer-game integration; publish ABI/version/provenance and checksummed artifacts. CI green at the exact PR head is required before merge.

## Build and test

From the repository root:

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DHYR_ENABLE_SANITIZERS=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

The Jolt backend is still optional and must be tested in a separate build with `-DHYR_ENABLE_JOLT_PHYSICS=ON`. The native tests added in this increment do not require a GPU, network socket or third-party service.
