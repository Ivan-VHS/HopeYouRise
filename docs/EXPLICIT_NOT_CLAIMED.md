# Explicitly Not Claimed

**Project:** HopeYouRise Engine (HYR)  
**Document type:** Capability boundary and release-claim policy  
**Status:** Normative project disclaimer  
**Last updated:** 2027-01-01

This document defines what HopeYouRise must not advertise as implemented, supported, complete, or production-ready without additional implementation and verification evidence.

These are deliberate scope boundaries, not a ban on future development. They prevent architectural targets, prototypes, test doubles, isolated algorithms, and host-integration plans from being described as finished systems.

## 1. Graphics and rendering

HopeYouRise does **not** claim to provide:

- a production Vulkan renderer;
- a production Direct3D 12 renderer;
- a production Metal renderer;
- a production WebGPU renderer;
- a production swapchain or presentation implementation;
- a production shader compiler or shader-compilation pipeline.

The existing CPU reference renderer, draw-command generation, graphics technique catalog, API abstractions, command descriptors, mock devices, sample output, or shader source files do not establish a production hardware backend.

Do not claim hardware-device compatibility, frame-time guarantees, GPU resource-lifecycle safety, swapchain recovery, shader compilation, or production presentation support until those behaviors are implemented and validated against named backends and target platforms.

## 2. Physics, collision, and navigation

HopeYouRise does **not** claim to provide:

- a complete 3D rigid-body physics system;
- continuous collision detection for arbitrary shapes;
- a joints or constraints solver;
- production navigation or a production navigation-mesh system.

The existing 2D AABB contact response and 3D AABB contact/query foundations are bounded geometry capabilities. Deterministic combat rules, frame-data windows, attack hitboxes, hurtboxes, pushboxes, or discrete AABB overlap tests are not a general rigid-body simulation.

Do not infer stable 3D physical simulation, arbitrary-shape CCD, joint constraints, deformable bodies, dynamic-world support, or production pathfinding from isolated geometry and gameplay-collision code.

## 3. Content pipeline and authoring tools

HopeYouRise does **not** claim to provide:

- a complete content cooker;
- a general-purpose asset-streaming service;
- a full scene editor;
- a complete game-authoring IDE.

Texture registration, bounded BMP import, scene serialization, edit-command history, an asset registry, a file reader, or a debug panel do not by themselves constitute a complete content pipeline or authoring environment.

Do not advertise general asset streaming, production hot reload, dependency-aware cooking, end-to-end scene authoring, or complete game-production tooling without evidence for the complete workflow, including validation, dependency handling, caching/versioning, failure recovery, and release integration.

## 4. Online services and rollback networking

HopeYouRise does **not** claim to provide:

- authenticated online transport;
- a matchmaking service;
- a production rollback coordinator.

Local deterministic simulation, state hashing, input timelines, snapshot/rollback primitives, replay files, loopback tests, or a network-shaped interface do not establish authenticated online multiplayer or a production rollback service.

Do not claim session authentication, secure peer connectivity, NAT traversal, matchmaking, production rollback coordination, anti-cheat protection, or online service availability unless those systems exist and have been validated end to end.

## 5. Operating-system and device integration

HopeYouRise does **not** claim to provide:

- operating-system privileges or privileged system integration;
- a kernel module;
- built-in device polling;
- a process launcher.

A platform abstraction, host-provider interface, mocked input source, test adapter, command-line helper, or user-space library does not establish privileged OS integration, native device discovery/polling, kernel support, process supervision, or process launching.

Window, input, clock, surface, and device-provider responsibilities remain explicit host-integration boundaries. Do not imply that HYR installs drivers, loads kernel code, polls devices in the background, or launches/manages external processes unless a separately reviewed implementation proves that behavior on the stated operating systems.

---

## Capability claim levels

Every public capability claim must identify its implementation owner and evidence.

| Level | Minimum evidence | Permitted wording |
|---|---|---|
| Planned | Approved design, issue, or roadmap entry | “Planned”, “proposed”, “target” |
| Prototype | Identifiable experimental code and a reproducible demo or test | “Prototype”, “experimental”, “limited” |
| Implemented | Owning code plus repeatable tests for the stated behavior | “Implemented”, with limitations stated |
| Production-ready | Target-platform integration, failure-path tests, packaging, release validation, and a documented support matrix | “Production-ready” only for validated targets |

## Evidence checklist

Before adding a capability to the README, website, release notes, or marketing material, verify:

1. The implementation exists in this repository or is linked to a clearly identified, versioned dependency.
2. The claimed behavior is covered by repeatable tests at the correct layer.
3. Platform-specific behavior has been exercised on the platforms being named.
4. Failure paths and unsupported configurations are documented.
5. The shipped artifact includes the implementation and its required dependencies.
6. The wording does not exceed what the evidence demonstrates.

A specification, interface, descriptor, mock, test double, sample, catalog entry, or roadmap row is not sufficient evidence for a production claim.

## Change control

Removing or narrowing a non-claim requires implementation evidence, test evidence, and an explicit documentation update in the same change set. A design proposal, API declaration, roadmap update, or external dependency announcement is not sufficient.

When evidence is incomplete, retain the non-claim or downgrade the capability wording to the level the evidence actually supports.
