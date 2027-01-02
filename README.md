<!-- HopeYouRise README · English · top-tier repository identity v1 -->
<!-- HopeYouRise / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="HopeYouRise editorial identity cover" width="100%" />
<h1>HopeYouRise — Reusable C17 Game Engine</h1>
<p><strong>Deterministic simulation, bounded runtime primitives and portable game integration.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## Overview

HopeYouRise (HYR) is a reusable, standalone game-engine project — not a game-specific application. Its standalone, bounded C17 runtime provides deterministic simulation, entity management, a CPU reference renderer, collision queries and integration contracts. Games using HYR own their characters, rules, levels, authored assets, campaigns and balance.

## Runtime capabilities

- World and entity foundation: caller-owned world storage, generation-qualified entities and bounded Q16.16 fixed-step simulation.
- Deterministic state: stable state hashing and predictable draw-command generation.
- CPU reference renderer: ARGB8888 output, texture registration and bounded BMP import.
- Collision foundations: 2D AABB contact response and 3D AABB contact/query primitives.
- Rendering utilities: native CPU 2D/3D algorithms and a bounded catalogue of 35 graphics techniques; these are reference/CPU paths, not a qualified hardware GPU renderer.
- Optional 3D physics: Jolt 5.6.0 adapter behind `HYR_ENABLE_JOLT_PHYSICS`, with static/kinematic/dynamic bodies, box/sphere/capsule/convex-hull shapes, fixed/hinge joints, raycasts and linear-cast CCD for dynamic bodies. It is excluded from the default build.
- Animation and scenes: tick-based sprite-frame clips plus a new bounded Q16.16 property-motion evaluator (Step, Linear and Smoothstep); scene serialization and edit-command history. The editor timeline, persistent motion clips and skeletal animation remain staged work.
- Rollback primitives: snapshots and input-timeline foundations for deterministic replay workflows.
- Input runtime: generation-safe device slots, bounded events, action bindings, SOCD resolution and tick-indexed motion recognition.
- Fighting-game simulation: data-driven move windows, hitbox/hurtbox/pushbox separation, clash/trade resolution, guard, hitstop, stun, cancel classes and event receipts.
- Utility AI, particles and camera rigs built from bounded runtime primitives.

## Engine integration model

```text
Game-owned content and rules → Reaper gameplay policy and integration contracts → HopeYouRise C17 runtime → deterministic simulation and CPU reference rendering → host-provided window, input, clock and device services.
```

## Quick start

The standalone engine requires CMake 3.16+ and a C17-capable compiler. The editor requires .NET 10 and a compatible Avalonia environment. Optional Zig conformance uses Zig 0.17.1. Reaper CLI/runtime is required for the integration contract suite.

## Native runtime build

Build and test the standalone runtime:

```bash
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Desktop editor

Build and run the desktop editor:

```bash
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

The platform-specific hyr_editor_bridge library must be available in the editor output's native directory, or selected through the HYR_NATIVE_LIBRARY environment variable.

## Reaper conformance

```bash
reaper integrations/reaper/tests/portfolio_conformance.rpr
```

Optional Zig 0.17.1 numeric/geometry conformance:

```bash
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

## Scope and maturity

The current runtime does not claim a qualified hardware GPU renderer, a complete universal 3D scene editor, a full animation timeline, 2D/3D skeletal animation, arbitrary-shape continuous collision detection, production character controllers, production navigation, or a complete 3D asset/render pipeline. An optional Jolt 5.6.0 adapter already provides a bounded set of 3D rigid-body shapes, fixed/hinge constraints, raycasts and linear-cast CCD, but it is opt-in and must be built/tested separately. This does not imply general-purpose CCD, arbitrary production joint coverage or deterministic cross-platform physics. CPU 2D/3D algorithms remain reference paths, not a qualified GPU backend. Authenticated online transport, matchmaking and a production rollback coordinator are also not claimed.

## Architecture ownership

HopeYouRise owns bounded world state, entity lifecycle, fixed ticks, CPU reference rendering and engine-facing runtime primitives. Reaper owns game-domain policy, deterministic rules, asset/build manifests and conformance orchestration. The host supplies clock, input, session, window, surface and device services. Consuming games own their gameplay content and balance; they remain separate applications.

## Documentation

- [Engine architecture and staged roadmap](docs/)
- [Visual Authoring & Motion Studio v1 — English](docs/HYR_VISUAL_MOTION_STUDIO_V1.md)
- [Visual Authoring & Motion Studio v1 — Russian](docs/HYR_VISUAL_MOTION_STUDIO_V1.ru.md)
- [Editor project](src/editor/HyrEditor/HyrEditor.csproj)
- [Editor guide](src/editor/HyrEditor/README.md)
- [Reaper integration contracts](src/integrations/reaper/)
- [Source provenance](src/provenance/SOURCES.md)
- [License](LICENSE)

## Contributing and license

Contributions should preserve the separation between engine runtime, Reaper-owned game policy, host services and consuming-game content. See [LICENSE](LICENSE) and the provenance records in [provenance/SOURCES.md](src/provenance/SOURCES.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). HopeYouRise is the reusable engine. Games that consume it remain separate projects.</sub>

## Visual identity and evidence

The cover is an editorial brand asset, not an engine screenshot. Architecture diagrams explain runtime boundaries and are not proof that a game build is running. A genuine capture must identify the engine commit, consuming-game commit, host platform, renderer, content fixture and execution mode. The editor, reference renderer and standalone runtime have separate maturity and verification states; evidence for one does not certify the others.

<details>
<summary>Expanded engineering field guide · 2027</summary>

## Extended engineering field guide

This appendix is a maintainer reference for **HopeYouRise**. It expands the project-specific contract above; it does not claim that a planned feature already exists. A capability is current only when its implementation, tests and documentation agree. Treat every statement as a claim that must be traceable to code, configuration, a reproducible command or a captured result.

### How to read status

Use precise language. **Implemented** means code exists on the default branch; **verified** means the named check passed on the stated revision and environment; **experimental** means behavior or compatibility is still bounded; **planned** means no implementation claim is made. A passing host test is not proof of a freestanding target, a graphical session or a production deployment. State the exact lane that was checked.

### Architecture and ownership

Give every responsibility one primary owner. Keep policy, orchestration, domain rules, native execution, adapters and presentation separate where their trust or lifecycle differs. Public boundaries need a version, an input contract, an output contract, an error model and a compatibility rule. Cross-module calls must not quietly bypass the documented owner. When a boundary changes, update its consumer contract and its verification at the same time.

### Inputs, data and state

Treat files, network responses, user input, manifests and external tool output as untrusted until parsed and validated. Validate type, encoding, size, depth, numeric range and path semantics before performing side effects. Give persistent formats explicit versions. State transitions must be named and reviewable; describe what happens on restart, interruption, duplicate requests, partial writes and concurrent access. Prefer atomic updates and bounded recovery over silent repair.

### Failure behavior

Errors are part of the product contract. Give stable diagnostics to failures that users or automation need to recognize. Preserve the original cause, identify the affected resource and tell the operator the safe next action. Do not convert an unknown error into success, do not swallow failed cleanup, and do not retry a non-idempotent operation without a request identity or equivalent guard. A cancelled task must stop producing side effects after cancellation is acknowledged.

### Security and privacy

Use least privilege. Separate inspection from mutation, preview from execution, and a validated plan from permission to perform it. Destructive or remote actions require an explicit authorization path. Bound archives, parsers, decompression, recursion, output volume, time and memory. Never commit tokens, private keys, personal data or unredacted local paths. Logging should be useful without copying secrets or private payloads into long-lived records. Document what stays local and what crosses a process or network boundary.

### Reproducibility and evidence

A reproducible result names the source revision, build configuration, toolchain, platform, relevant inputs, parameters and command. For randomized or simulation workflows, record the seed and the clock model. For benchmarks, record the host and avoid universal rankings from one run. For release artifacts, retain checksums, manifests and provenance. A screenshot is evidence only when it is captured from a named running build and can be tied to its revision and environment; a diagram or concept render must be labelled as such.

### Performance and resource discipline

Set explicit budgets for memory, CPU, I/O, latency, startup time and retained data. Every unbounded loop, queue, cache, archive and recursive traversal needs a limit or a justified streaming strategy. Measure before optimizing, keep workloads stable, and compare like-for-like builds. Report warm-up, variance and the measurement environment. A fast microbenchmark does not prove application responsiveness, and a successful build does not prove runtime performance.

### Compatibility and integration

List the supported operating systems, architectures, compilers, runtimes and external tools. Distinguish required dependencies from optional integrations. Version contracts and define migration behavior before changing persistent formats or public interfaces. A compatibility adapter must reject unsupported inputs clearly; it must not silently reinterpret them. If a provider is optional, the core path should remain understandable and testable without it.

### Verification strategy

Use the narrowest test that can prove a claim, then add broader evidence where integration risk requires it. Unit tests check local rules; contract tests check boundaries; integration tests check real adapters; acceptance tests check user-visible outcomes; regression tests preserve previously fixed behavior. Static analysis, fuzzing, sanitizers and runtime tests answer different questions. Name each command and its scope. Never describe a partial suite as the complete project test suite.

### Interface quality and accessibility

A finished interface covers more than its default screen. Specify loading, empty, error, disabled, success, interrupted and permission-denied states. Preserve keyboard access, visible focus, readable contrast, meaningful labels, scalable layout and localization. Do not use decoration as a substitute for hierarchy. Screenshots should show a real state with enough context to understand the task; they must not hide errors, exaggerate capabilities or use fabricated telemetry.

### Release and change discipline

A release candidate needs a version, a change summary, a build recipe, tests, artifact inventory, checksums and known limitations. Keep signing separate from building; signing secrets belong only in the release environment. Record whether optional credentials or integrations were skipped. For a migration, describe the old format, the new format, the rollback path and the compatibility window. Do not label an artifact stable merely because it was uploaded.

### Review and contribution

Make changes small enough to review, but complete enough to prove. A pull request should explain the user or maintainer problem, the chosen boundary, compatibility impact, risk, tests and evidence. Update documentation with behavior changes. Keep generated files reproducible and explain their source. Remove obsolete examples only after references and consumers are migrated. Reviewers should be able to trace each important claim to a changed file or an executed check.

### Documentation and maintenance

Treat documentation as an interface. Use stable headings, working relative links, explicit prerequisites and commands that start from a stated directory. Mark platform-specific steps. Separate current behavior from proposals and historical notes. When a command fails, give the likely cause and the next diagnostic step rather than promising a universal fix. Keep the README focused on orientation; link to deeper guides for exhaustive detail.

### Visual evidence policy

Brand covers are identity artwork. Architecture illustrations are diagrams. Interface concepts are prototypes. Only a captured application frame from a real build is a screenshot. Keep these categories separate in filenames, alt text and captions. A published capture should note application version, commit, OS, rendering or media backend, sample data and capture date. Do not publish secrets, private customer data or a fabricated state.

### Maintainer hand-off

A new maintainer should be able to find the canonical entry point, run the smallest meaningful check, locate the architecture map, understand the security boundary, reproduce a reported failure and identify the next safe change. If any of these steps depends on private knowledge, add the missing explanation or a script that makes the operation repeatable. A project is not maintainable merely because its code compiles on one developer machine.

### Operating principle

Prefer explicit contracts over folklore, measurements over adjectives, evidence over confidence and recoverable behavior over hidden magic. Keep the repository honest: implemented work is described as implemented, uncertain work is labelled as uncertain, and missing evidence is recorded as missing. This field guide is a quality standard for ongoing work, not a certificate that every item is already satisfied.

### Control catalogue


#### 01. Mission and non-goals

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 02. Capability maturity

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 03. Source of truth

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 04. Module ownership

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 05. Public API

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 06. Internal API

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 07. Data model

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 08. Schema versioning

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 09. Serialization format

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 10. Input parsing

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 11. Input validation

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 12. Default values

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 13. Resource limits

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 14. Numeric bounds

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 15. Filesystem paths

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 16. Permission model

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 17. State machine

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 18. Lifecycle transitions

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 19. Concurrency

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 20. Locking strategy

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 21. Cancellation

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 22. Retry policy

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 23. Deadlines and timeouts

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 24. Deterministic ordering

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 25. Seed management

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 26. Clock sources

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 27. Randomness

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 28. Persistence

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 29. Atomic writes

</details>

---

> 厚积其基，方成其势。
