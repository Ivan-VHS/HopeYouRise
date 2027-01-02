# HopeYouRise Material Surface v1

## Scope

This document describes HopeYouRise's bounded C17 per-pixel metallic/roughness PBR surface path. The renderer clips world-space position/normal varyings in homogeneous clip space, perspective-correctly reconstructs them at each covered pixel, evaluates the existing GGX evaluator and maps linear HDR through ACES. It is a CPU reference raster path, not a complete AAA or device-backed renderer. It does not add a Vulkan/DX12 backend, shader compilation, texture streaming, tangent-space normal maps, screen-space reflections, ray tracing or neural inference.

## API

Header: `hyr/hyr_material.h`  
Implementation: `src/material.c`

- `Hyr3DMaterial`: linear base color, opacity, metallic, roughness, ambient occlusion, emissive HDR color, clearcoat and clearcoat roughness.
- `Hyr3DLight`: world-space direction to the light, RGB radiance color and bounded intensity.
- `Hyr3DLightingEnvironment`: camera position, ambient RGB/intensity, exposure, pointer to at most eight direct lights.
- `Hyr3DFragment`: world-space position and normal reconstructed at the raster pixel.
- `Hyr3DMaterialClipVertex` / `Hyr3DMaterialRasterVertex`: six world-space varyings (position.xyz + normal.xyz), carried through homogeneous clipping and perspective-correct interpolation.
- `hyr3d_clip_material_triangle`: bounded six-plane homogeneous clipping for material varyings.
- `hyr3d_material_clip_to_raster_vertex`: maps clipped vertices to the reversed-Z screen/depth domain.
- `hyr3d_raster_triangle_material`: top-left-rule triangle rasterizer with reciprocal-w reconstruction, per-pixel GGX evaluation, ACES output and reversed-Z depth test/write.
- `hyr3d_material_validate`: rejects invalid/non-finite values, metallic/roughness outside the physical domain, clearcoat and HDR emissive over the configured bound.
- `hyr3d_lighting_environment_validate`: checks camera, ambient and every light; no more than eight lights.
- `hyr3d_material_evaluate`: computes a linear HDR surface response. Output is assigned only after successful validation/evaluation.
- `hyr3d_material_shade_argb`: evaluates the material, applies HopeYouRise ACES tonemapping and writes material opacity into the ARGB alpha channel.

The module uses the renderer's existing GGX routine, rather than introducing a parallel BRDF implementation. Clearcoat is a second dielectric GGX lobe. AO attenuates ambient diffuse response; it is not a baked or screen-space occlusion solution. Emissive is additive linear HDR.

## Rift Warden consumer path

Rift Warden's OBJ importer generates area-weighted smooth vertex normals. Its MTL importer preserves legacy `Kd` and `Ns`, and additionally accepts:
- `Pr`: explicit perceptual roughness (clamped to the minimum safe value 0.045);
- `Pm`: metallic [0,1];
- `Pao`: ambient occlusion [0,1];
- `Ke`: emissive RGB, bounded [0,64] per channel;
- `d` / `Tr`: opacity / transparency;
- `Pc` / `Pcr`: clearcoat weight and roughness;
- `two_sided`: material metadata.

Legacy `Ns` maps to a bounded roughness approximation when an explicit `Pr` is absent. The renderer transforms smooth normals with the inverse-transpose model matrix, clips world-space position and normal, reconstructs both with reciprocal-w perspective correction at each covered pixel, and evaluates the material at that pixel before writing color and reversed-Z depth. This is **per-pixel PBR using interpolated geometric normals**; it is not tangent-space normal-mapped shading. Texture coordinates and authored normal maps are still not loaded by this OBJ subset.

## Validation

`tests/test_material.c` checks material/environment bounds, multi-light/AO/emissive/clearcoat/opacity, per-pixel color variation across an interpolated-normal surface and rejection of non-finite varyings. `tests/test_material_raster.c` covers clipping, capacity limits, per-pixel shading, depth ordering and fail-closed invalid materials. The dedicated `graphics-material-surface.yml` matrix builds and executes both conformance targets with C17 on Linux and Windows.

The application consumer has separate MTL parsing and render regression tests. Its full visual result is verified by the RIFT WARDEN Windows workflow.

## Deliberate future stages

1. Extend the per-pixel varyings with tangent frames, UVs and material IDs, then add bounded texture/sampler evaluation.
2. Add bounded texture resources (sRGB base color, linear ORM, normal and emissive), explicit sampler state and validated KTX2/Basis import.
3. Add shadow maps, contact shadows, image-based lighting and prefiltered specular environment maps.
4. Add alpha mask and sorted alpha blend stages; the current surface opacity field is data/alpha output, not a full transparent draw queue.
5. Add device-backed Vulkan/D3D12 resource and shader adapters only when their runtime dispatch and synchronization paths are implemented and tested.
6. Add adaptive tessellation/displacement and temporal/neural reconstruction only with measured frame budgets and deterministic fallback.

No stage is described as implemented until it has a concrete API, implementation, tests and an exercised runtime path.
