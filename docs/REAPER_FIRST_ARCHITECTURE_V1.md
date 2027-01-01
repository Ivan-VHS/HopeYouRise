# Reaper-only architecture — HopeYouRise

**Status:** MIGRATION_IN_PROGRESS  
**Canonical implementation language:** Reaper (.rpr)  
**Executable adoption contract:** [reaper/portfolio_adoption_v1.rpr](../reaper/portfolio_adoption_v1.rpr)  
**Executable profile test:** [reaper/tests/portfolio_adoption_v1_tests.rpr](../reaper/tests/portfolio_adoption_v1_tests.rpr)

## Project responsibility

Reusable game-engine policy, deterministic simulation orchestration, gameplay extension contracts, rendering and input integration, asset/build pipelines and engine validation; consuming games remain separate applications.

All product behavior, domain rules, application policy, validators, orchestration, generators, developer tools, tests and release logic must be implemented in Reaper. Reaper is the only implementation language for this repository.

## Legacy implementation blockers

The migration inventory identifies the following existing implementation surfaces for replacement:

- C17 game-engine runtime and C ABI implementation
- C#/.NET editor and host implementation
- optional Zig conformance and native kernels
- tracked Python compatibility and build/test tools

These are migration blockers, not permitted target architecture. Do not remove a legacy component until its Reaper replacement is executable and differential conformance evidence passes.

## Permitted external contracts

The only non-Reaper boundaries are documented platform or interoperability contracts:

- OS window, input, process and filesystem ABI
- GPU command, shader-binary, swapchain and presentation protocols
- CPU ISA, executable format and calling conventions
- device and controller input binary contracts

The interface description may be external; all adapter logic, validation, effect policy, resource bounds, error mapping, retries, lifecycle and product decisions remain Reaper-authored. No native-language shim is permitted.

## Migration acceptance

1. Inventory every tracked implementation, workflow, generated source, package entry point and test.
2. Reimplement actual behavior in Reaper; preserve domain-specific ordering, numeric, concurrency, failure and recovery semantics.
3. Connect required OS or protocol functions only through versioned binary/protocol contracts and Reaper-authored adapters.
4. Add positive, negative, boundary, malformed-input, deterministic-replay and resource-limit fixtures.
5. Compare observable results against the existing implementation before retiring it.
6. Replace build, test, packaging, installation and release logic with Reaper-owned tooling; remove CMake and foreign-language dependencies.
7. Verify a clean checkout using the signed Reaper stage-0 bootstrap and deterministic self-rebuild.

A profile, wrapper or renamed source file is not proof of migration. This repository remains **MIGRATION_IN_PROGRESS** until all target paths and acceptance gates have executable evidence.
