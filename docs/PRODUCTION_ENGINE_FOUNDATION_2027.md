# HopeYouRise — production engine foundation (2027-01-01)

This increment adds executable foundations for 3D authoring data, renderer providers and multiplayer datagrams. It deliberately does **not** claim that a production Vulkan/WebGPU backend, a complete 3D Studio workflow or a secure online service is finished.

## Delivered in this branch

| Area | Executable evidence | Contract and current boundary |
|---|---|---|
| 3D scene document | `engine/hyr/src/scene3d.c`, `include/hyr/hyr_scene3d.h` | Versioned little-endian `HYR3DS1` format; bounded entities/materials; parent hierarchy; transforms; mesh, camera, light and rigid-body authoring components; PBR material values and opaque texture/mesh asset IDs; CRC32; staged decode and structural validation. |
| 3D scene regression tests | `engine/hyr/tests/test_scene3d.c` | Round-trip, hierarchy, component/material validation, CRC failure and no-partial-mutation checks. |
| Renderer provider ABI | `engine/hyr/include/hyr/hyr_render_device.h`, `src/render_device.c` | Vulkan and WebGPU provider identities; ABI/version and capability negotiation; portable vertex/index/material/draw frame packet; packet validation; resize generation; begin/submit/abort/present lifecycle; device-lost state. |
| Renderer lifecycle regression tests | `engine/hyr/tests/test_render_device.c` | A fake provider verifies provider admission, malformed packet rejection, resize, submission abort and device-loss handling. |
| Multiplayer datagram protocol core | `engine/hyr/include/hyr/hyr_net.h`, `src/net.c` | Session/peer-scoped packet envelope; fixed 1,200-byte datagram ceiling; version and type validation; CRC32; sequence numbers; 32-packet replay window; acknowledgement and acknowledgement-bit tracking. |
| Network protocol regression tests | `engine/hyr/tests/test_net.c` | Packet framing, sequence handling, out-of-order delivery, duplicate filtering, wrong-session rejection, checksum errors and bounds. |
| Build integration | `engine/hyr/CMakeLists.txt` | New C17 modules and regression tests are part of the normal native build/test targets. |

## Important limits — do not advertise these as complete

### Vulkan and WebGPU

The new renderer code is a **provider ABI and validated submission lifecycle**, not a Vulkan or WebGPU implementation. There is no native provider in this increment. No Vulkan instance/device/swapchain, WebGPU adapter/device/surface, shader compilation or reflection, GPU resource allocator, descriptor binding, synchronization/barriers, texture upload, render graph, actual hardware draw, presentation or device recovery implementation has been integrated.

The host remains responsible for creating the window and surface and granting provider access. A provider must implement the ABI behind the host's capability boundary. Production admission requires at least one real provider and target-hardware evidence before marking the graphics backend available.

### 2.5D and 3D scene workflow

The 3D document format stores authoring data and component descriptors. The current Avalonia Studio is still the existing 2D-oriented authoring slice. This increment does not add a 3D viewport, transform gizmos, material inspector, mesh/material asset browser, component add/remove UI, prefabs, play-mode change isolation or scene hot reload. The 3D scene document is not yet connected to the editor bridge.

The existing CPU 3D algorithms remain reference primitives; they are not a complete GPU render pipeline. The production 2.5D path still needs depth/parallax composition, camera modes, transparent sorting, lighting/shadow integration and a measured scene-to-frame pipeline. The production 3D path still needs glTF/KTX2 asset admission, mesh GPU upload, material binding, skeletal animation, render graph passes, post-processing and profiling.

### 3D physics serialization

The 3D scene format persists a **rigid-body authoring descriptor** (shape, motion kind, dimensions, mass and material response parameters). It does not serialize a live Jolt world. It does not preserve Jolt body/constraint IDs, body generations, linear/angular velocity, accumulated forces, contacts, manifolds, sleep state, constraint warm-start data or solver internals.

Production live-world persistence needs a Jolt-versioned state adapter with stable engine-side body/entity IDs, a versioned snapshot schema, staged restore, dependency-order reconstruction, deterministic state checks and compatibility tests across supported Jolt versions. Do not load untrusted state directly into Jolt without validation and resource budgets.

### Multiplayer

The packet codec is a **transport protocol core**, not a complete multiplayer service. The engine intentionally does not open sockets. There is no UDP socket provider in this increment, no authenticated handshake, AEAD encryption, key rotation, anti-replay authentication, reliable retransmission/congestion control, fragmentation, NAT traversal, relay, matchmaking, lobby/session service, authoritative server, lag compensation or coordinated rollback.

CRC detects accidental corruption only; it is not cryptographic integrity or identity proof. Peer IDs and session IDs are routing fields until a host authenticates them. The host must bind the peer route to an authenticated session before accepting gameplay traffic. The current acknowledgement bitmap is a receipt primitive, not a reliability protocol by itself.

## Production completion gates

1. **Renderer:** implement and qualify one real backend first; then the second. Run API validation layers, RenderDoc captures, resize/minimize/device-loss tests, resource lifetime and synchronization tests, shader compile/reflection tests, image correctness fixtures and frame-time budgets on named hardware.
2. **2.5D/3D pipeline:** connect scene data to a canonical render snapshot; add glTF/KTX2 import with provenance and bounded decoding; material/shader permutation validation; camera, depth, transparency, lighting and shadow passes; deterministic editor-to-runtime round-trip fixtures.
3. **Studio:** connect the 3D document and asset database to a versioned ABI; add component schemas, material/mesh inspectors, viewport picking/gizmos, undoable document commands, safe play-mode isolation, prefab/variant workflows and autosave recovery. UI controls must be backed by executable native state, not mock controls.
4. **Physics:** persist and restore live Jolt state through a stable HYR-owned identity layer; test body/joint lifecycle, CCD, solver restoration, invalid/corrupt archives, limits, version mismatch and repeatable simulation fixtures.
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
