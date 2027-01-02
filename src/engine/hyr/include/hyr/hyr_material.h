#ifndef HYR_MATERIAL_H
#define HYR_MATERIAL_H

#include "hyr/hyr_render_plus.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR3D_MATERIAL_MAX_LIGHTS 8u
#define HYR3D_MATERIAL_MAX_HDR_VALUE 64.0f
#define HYR3D_MATERIAL_MIN_ROUGHNESS 0.045f

typedef struct Hyr3DMaterial {
    Hyr3DVec3 base_color;
    float opacity;
    float metallic;
    float roughness;
    float ambient_occlusion;
    Hyr3DVec3 emissive;
    float clearcoat;
    float clearcoat_roughness;
} Hyr3DMaterial;

typedef struct Hyr3DLight {
    Hyr3DVec3 direction_to_light;
    Hyr3DVec3 color;
    float intensity;
} Hyr3DLight;

typedef struct Hyr3DLightingEnvironment {
    Hyr3DVec3 camera_position;
    Hyr3DVec3 ambient_color;
    float ambient_intensity;
    float exposure;
    const Hyr3DLight *lights;
    uint32_t light_count;
} Hyr3DLightingEnvironment;

typedef struct Hyr3DFragment {
    Hyr3DVec3 world_position;
    Hyr3DVec3 world_normal;
} Hyr3DFragment;

HyrRenderStatus hyr3d_material_validate(const Hyr3DMaterial *material);
HyrRenderStatus hyr3d_lighting_environment_validate(
    const Hyr3DLightingEnvironment *environment);

/* Evaluates a bounded metallic/roughness surface in linear HDR space.
 * The caller supplies world-space position and normal. No device, texture,
 * shader compiler or global resource state is accessed by this function. */
HyrRenderStatus hyr3d_material_evaluate(
    const Hyr3DMaterial *material,
    const Hyr3DFragment *fragment,
    const Hyr3DLightingEnvironment *environment,
    Hyr3DVec3 *out_linear_hdr);

/* Applies the HopeYouRise ACES display transform and writes opacity to alpha. */
HyrRenderStatus hyr3d_material_shade_argb(
    const Hyr3DMaterial *material,
    const Hyr3DFragment *fragment,
    const Hyr3DLightingEnvironment *environment,
    uint32_t *out_argb);

#ifdef __cplusplus
}
#endif
#endif
