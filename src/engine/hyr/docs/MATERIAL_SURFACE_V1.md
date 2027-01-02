# HopeYouRise Material Surface v1

## Scope

This document describes the first executable PBR surface layer added to HopeYouRise. It is deliberately narrower than a complete AAA rendering pipeline: it evaluates bounded metallic/roughness materials in linear HDR using the existing GGX evaluator and ACES display transform. It does not add a Vulkan/DX12 device backend, shader compilation, texture streaming, per-pixel normal maps, screen-space reflections, ray tracing or neural inference.

## API

Header: `hyr/hyr_material.h`  
Implementation: `src/material.c`

- `Hyr3DMaterial`: linear base color, opacity, metallic, roughness, ambient occlusion, emissive HDR color, clearcoat and clearcoat roughness.
- `Hyr3DLight`: world-space direction to the light, RGB radiance color and bounded intensity.
- `Hyr3DLightingEnvironment`: camera position, ambient RGB/intensity, exposure, pointer to at most eight direct lights.
- `Hyr3DFragment`: world-space position and normal.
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

Legacy `Ns` maps to a bounded roughness approximation when an explicit `Pr` is absent. The renderer transforms normals with the inverse-transpose model matrix, evaluates the material at the three world-space vertices, passes the shaded ARGB values through the renderer's clipping stage, then relies on the existing perspective-correct interpolation and depth rasterizer. This is **smooth-normal Gouraud PBR**, not per-pixel normal-mapped shading. Texture coordinates and authored normal maps are still not loaded by this OBJ subset.

## Validation

`tests/test_material.c` checks material/environment input bounds and the effects of multi-light, AO, emissive, clearcoat and opacity in the native evaluator. The dedicated `graphics-material-surface.yml` matrix builds the library and this conformance target with C17 on Linux and Windows.

The application consumer has separate MTL parsing and render regression tests. Its full visual result is verified by the RIFT WARDEN Windows workflow.

## Deliberate future stages

1. Extend the rasterizer to interpolate world position, world normal, tangent frame, UV and material ID per pixel, then call the material evaluator from a fragment callback or tiled surface pass.
2. Add bounded texture resources (sRGB base color, linear ORM, normal and emissive), explicit sampler state and validated KTX2/Basis import.
3. Add shadow maps, contact shadows, image-based lighting and prefiltered specular environment maps.
4. Add alpha mask and sorted alpha blend stages; the current surface opacity field is data/alpha output, not a full transparent draw queue.
5. Add device-backed Vulkan/D3D12 resource and shader adapters only when their runtime dispatch and synchronization paths are implemented and tested.
6. Add adaptive tessellation/displacement and temporal/neural reconstruction only with measured frame budgets and deterministic fallback.

No stage is described as implemented until it has a concrete API, implementation, tests and an exercised runtime path.
