# HYR Zig conformance module

This directory contains a small, dependency-free Zig implementation of the numerical and geometry rules shared with the C17 HYR runtime.

## Scope

- Saturating signed Q16.16 addition and subtraction.
- Q16.16 multiplication and division with truncation toward zero.
- Bounded AABB overlap detection with deterministic axis tie-breaking.
- Unit tests for overflow, division by zero, edge contact and tie behavior.

The C17 library remains the authoritative runtime and ABI. This Zig module is a native conformance surface and a base for future Zig-owned host adapters; it does not duplicate world storage, entity lifecycle, rendering, or physics ownership.

## Toolchain

The tested toolchain target is Zig 0.17.1, recorded in `.zigversion`.

Run:

```sh
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

No Python interpreter, Python package manager, Python-generated source, or Python runtime is part of this build path.
