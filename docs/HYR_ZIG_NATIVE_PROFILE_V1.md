# HYR native language profile: C17 + Zig

**Task:** `2027-01-01-hyr-zig-native-profile`  
**Owner:** HopeYouRise  
**Status:** implementation added; CI execution pending

## Language ownership

- **C17** remains the canonical HYR runtime and stable public C ABI.
- **Zig 0.17.1** provides native conformance tests for fixed-point arithmetic and AABB contact decisions. It may grow into explicit host-side adapters after the ABI contract is qualified.
- **Python is excluded** from the HopeYouRise build, test and release path. The repository does not require a Python interpreter, package manager, generated Python code or Python package metadata.

This is an additive profile. Zig does not silently replace C17 implementations or become a second owner of world state.

## Conformance invariants

1. Signed Q16.16 values use a scale of 65,536.
2. Arithmetic saturates to the signed 32-bit range instead of wrapping.
3. Multiplication and division truncate toward zero, matching the current C implementation's integer division semantics.
4. AABB edge touching is not an overlap.
5. Equal X/Y penetrations select the X axis, matching `hyr_physics_solve`.
6. Extents must be positive before a contact is returned.
7. The Zig layer is pure and deterministic: no heap allocation, file access, clock access, random source or global mutable state.

## Verification

The Zig tests are run independently using the pinned compiler version. C17 tests remain in the existing CMake/CTest workflow. The two test suites are complementary; neither is represented as evidence that a production GPU backend or full 3D solver exists.

## Archive exclusion policy

For the HopeYouRise release bundle, exclude Python source and runtime artifacts (`.py`, `.pyc`, `__pycache__`, `pyproject.toml`, `requirements*.txt`, virtual environments and Python-only CI jobs). Do not delete Python files from other source repositories: this rule governs the HopeYouRise bundle only, and source repositories retain their own ownership and build requirements.

## Maturity boundary

The initial Zig implementation is a conformance module, not a complete Zig rewrite or a production C ABI wrapper. CI must pass on the exact commit before this addition is marked verified.
