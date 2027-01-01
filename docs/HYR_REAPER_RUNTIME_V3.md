# HYR Reaper runtime integration v3

**Canonical source language:** Reaper `.rpr` in `Ivan-VHS/Reaper`  
**Native runtime:** bounded C17 HYR  
**Numerical conformance:** Zig 0.17.1  
**Task:** `2027-01-01-hyr-reaper-runtime-expansion-v2`

## What this mirror contains

`integrations/reaper/games/hope_you_rise/runtime/` mirrors the canonical Reaper policy modules:

- world lifecycle and generation-qualified command envelopes;
- half-open spatial queries and deterministic grid-cell mapping;
- animation graphs with rational playback rates;
- rollback/input ordering and bounded replay-window planning;
- asset DAG validation and deterministic cook order;
- fixed-step particle emission and expiry;
- frame-graph resource/pass validation;
- integer utility AI;
- normalized input and short motion buffers;
- independently derived deterministic random streams;
- Q16.16 affine transform hierarchy;
- bounded weighted navigation graph;
- priority-ordered immutable event envelopes;
- scene-chunk residency and eviction policy;
- PBR material descriptors and transparent sorting rules.

The mirrored source is for integration review and reproducible packaging. Reaper owns the `.rpr` policy source; HopeYouRise's C17 world remains the only mutable engine world.

## Cross-boundary invariants

1. Reaper commands contain a world generation, monotonic sequence and identified tick.
2. Handles carry slot and generation. Recycled slots invalidate stale references.
3. Rendered overlap, animation state and AI proposals do not create combat hit receipts.
4. Rollback metadata is not a replacement for native snapshots or authenticated networking.
5. Asset and scene-chunk contracts describe admission; the host performs file/network operations.
6. Frame-graph validation is not GPU device creation or presentation.
7. Deterministic RNG is for simulation/replay reproducibility, not security or cryptography.
8. Input is normalized by the host and admitted by tick; Reaper does not poll hardware.
9. Python remains outside the standalone HYR archive. It is used only by the existing Reaper toolchain's own CI to launch the reference interpreter/VM.

## Regression source

`integrations/reaper/tests/hope_you_rise_runtime_v2.rpr` mirrors the Reaper integration fixture. The canonical executable test is `Ivan-VHS/Reaper/tests/hope_you_rise_runtime_v2.rpr`, run through both the reference interpreter and VM.

## Current verification

GitHub Actions runs the Reaper source check, reference execution, VM execution and the native C17/Zig build. Commits are present; this integration is not labelled verified until those workflows pass on the same source revision.
