# HopeYouRise 3D Graphics Extensions v2

**Module:** `src/engine/hyr/include/hyr/hyr_render_plus.h`  
**Implementation:** `src/engine/hyr/src/render_plus.c`  
**Regression suite:** `src/engine/hyr/tests/test_render_plus.c`  
**Runtime:** deterministic, allocation-free C17 reference path.

## Reversed-Z 3×3 PCF shadow filtering

`hyr3d_shadow_pcf_3x3` consumes a caller-owned D24 depth map and returns a nine-sample visibility estimate. Because HYR uses reversed-Z, a sample is an occluder when its depth is greater than the receiver depth plus bias. Out-of-map taps are treated as lit. The API validates dimensions, pitch, buffer capacity, 24-bit depth words, finite UVs and output/input aliasing before publishing the result.

This is a filtering primitive only. The engine does not claim that it automatically builds cascades, chooses light frusta or supplies production shadow-map fitting.

## Four-influence skeletal skinning

`hyr3d_skin_vertices` applies linear blend skinning to caller-owned vertex arrays. Every vertex contains four bone indices and four UNORM16 weights; non-zero influences must reference an existing bone and the four weights must sum exactly to 65,535. The bone palette is limited to 256 affine matrices.

Position transforms use the affine bone matrix. Normal transforms use the inverse-transpose of its upper-left 3×3 matrix and are normalized after blending, so non-uniform bone scale does not silently use the wrong normal transform. Singular or non-affine matrices are rejected.

The routine performs a complete validation/preflight pass before writing either output array. Output/input or output/output memory overlap is rejected. It allocates no memory and retains no caller pointers.

## Verification

The existing `test_render_plus` CTest target now covers shadow visibility, edge taps, invalid depth data, alias rejection, one- and two-bone skinning, output normals, invalid bone indices, malformed weight sums, and transactional output preservation. Run:

```sh
cmake -S src/engine/hyr -B build/hyr -DHYR_ENABLE_TESTS=ON -DHYR_ENABLE_SANITIZERS=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Passing this target verifies these CPU primitives only. It does not certify a GPU backend or a consuming game's final art/animation assets.
