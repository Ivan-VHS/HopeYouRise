# Cinematic Render Graph v1 Implementation Plan

> Implementation follows the task's RED/GREEN test discipline. The graph compiler is one independent, backend-neutral deliverable; GPU execution and the remaining visual effects are staged follow-on increments.

**Goal:** Add a bounded C17 render-graph compiler that produces deterministic pass ordering, resource barriers and transient allocation lifetimes for HopeYouRise.

**Architecture:** Keep the graph planner in the native engine and expose a C ABI. The planner accepts explicit capabilities from a future provider, validates graph/resource semantics, adds hazard dependencies, emits transition records and reuses transient slots only for non-overlapping compatible resources. The CPU renderer remains the reference path.

**Tech Stack:** C17, CMake, CTest, strict compiler warnings, AddressSanitizer, UndefinedBehaviorSanitizer, Clang static analysis.

**Spec:** User-provided cinematic rendering and visual pipeline specification, supplemented by current HYR source maturity notes.

## Global constraints

- Maximum 64 resources and 64 passes.
- Keep allocation caller-owned and graph compilation bounded.
- Fail closed on invalid dependencies, unsupported capabilities and uninitialized reads.
- Keep authoritative simulation separate from render cadence and post-processing.
- Never claim a GPU backend, shader compiler, ray tracing or hardware verification without a real provider and evidence.

## Review focus

- Pass array order differs from dependency order: explicit dependencies must determine a deterministic topological order.
- Resource read occurs before first write: reject the graph without publishing a partial plan.
- Imported resources begin in an external state: emit an external transition.
- Overlapping resource live ranges: never assign the same transient alias slot.
- Backend lacks async compute or a requested feature: report unsupported instead of silently enabling it.

## Tasks

### Task 1: Public graph contract
- Add `include/hyr/hyr_render_graph.h` with bounded resource/pass descriptors, capability masks, barrier/lifetime output structures and compile/status APIs.
- Add compile-time ABI version and fixed capacity limits.

### Task 2: Compiler implementation
- Add `src/render_graph.c` with descriptor validation, explicit topological ordering, hazard-derived dependencies, queue transition records and transient slot planning.
- Ensure output remains unchanged on any validation or scheduling failure.

### Task 3: Regression tests
- Add `tests/test_render_graph.c` for the accepted and rejected graph behaviors in the review-focus section.
- Run strict C17 tests, then ASan/UBSan, then static analysis.

### Task 4: Build and maturity integration
- Add the source to `src/engine/hyr/CMakeLists.txt` and register the focused CTest target.
- Update implementation status and technical documentation to state that this is a planner, not an executing GPU backend.

### Task 5: Portfolio integration
- Add role-specific contracts/evidence in all 13 repositories under one task ID.
- Update local `.portfolio/task.json` records and Reaper's canonical work order.
- Open draft PRs for review; do not merge or mark the task verified until the full matrix and CI gates pass.
