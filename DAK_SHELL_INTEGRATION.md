# DAK Shell integration contract

**Repository:** `Ivan-VHS/HopeYouRise`
**Status:** scoped integration contract added on the DAK Shell cross-platform feature branch; runtime adapter acceptance remains tied to the evidence listed below.

## Contribution

**Role:** host-input-render-conformance.

**Surface:** Mora host/input/window and frame presentation regression workload.

## Exposed capability scope

- Deterministic C17 engine smoke workload
- Host-provided clock/input/window interface checks
- CPU reference renderer output contract

**Platform scope:** Windows, Linux, macOS.

**Authority model:** unprivileged process/library integration.

## Verification commands

```sh
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Explicit non-goals

- HopeYouRise remains a reusable engine, not a game or compositor
- No hardware GPU backend is assumed
- Game-specific rules and assets remain with consuming games

## Integration rule

DAK Shell consumes only a versioned public contract and a host adapter that has passed its own tests. This document does not claim that an unfinished adapter, platform port, runtime integration or release artifact already exists. Update this contract together with implementation and test evidence when the exposed scope changes.