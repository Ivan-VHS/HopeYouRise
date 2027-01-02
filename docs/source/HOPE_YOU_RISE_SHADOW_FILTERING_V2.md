# HopeYouRise 3D shadow filtering v2

**Contract:** bounded CPU-side 3×3 percentage-closer filtering over a caller-owned reversed-Z depth map.

## API

hyr3d_shadow_pcf_3x3 is declared in hyr/hyr_render_plus.h. The caller supplies the depth buffer, byte length, dimensions and pitch, UV coordinates, receiver depth and a depth bias. The function returns visibility in the closed range 0–1.

- A stored depth larger than the receiver depth plus bias is treated as an occluder. This matches HYR's reversed-Z convention.
- Nine neighbouring samples are evaluated. Samples outside the map are treated as lit to avoid dark seams at the shadow-map border.
- Dimensions, pitch, storage size, UV values and 24-bit depth inputs are validated before the result is written.
- The function allocates no memory and does not retain the supplied buffer.

This is a filtering primitive, not a complete shadow system. It does not create shadow maps, fit cascades, rasterize a scene or prove a hardware GPU path. A host renderer remains responsible for those stages and for reporting which backend is actually available.

## Verification

src/engine/hyr/tests/test_render_plus.c covers fully shadowed and fully lit regions, partial coverage, map-edge behaviour and invalid UV rejection. Run the existing hyr-test_render_plus CTest target.
