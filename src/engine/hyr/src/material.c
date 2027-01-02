#include "hyr/hyr_material.h"

#include <math.h>
#include <stddef.h>

static int material_finite(float value)
{
    return isfinite(value) != 0;
}

static int material_vec3_finite(Hyr3DVec3 value)
{
    return material_finite(value.x) &&
        material_finite(value.y) &&
        material_finite(value.z);
}

static int material_vec3_in_range(Hyr3DVec3 value, float maximum)
{
    return material_vec3_finite(value) &&
        value.x >= 0.0f && value.x <= maximum &&
        value.y >= 0.0f && value.y <= maximum &&
        value.z >= 0.0f && value.z <= maximum;
}

static float material_clamp01(float value)
{
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static Hyr3DVec3 material_add(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return (Hyr3DVec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

static Hyr3DVec3 material_mul(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return (Hyr3DVec3){a.x * b.x, a.y * b.y, a.z * b.z};
}

static Hyr3DVec3 material_scale(Hyr3DVec3 value, float scale)
{
    return (Hyr3DVec3){value.x * scale, value.y * scale, value.z * scale};
}

static float material_dot(Hyr3DVec3 a, Hyr3DVec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static int material_normalize(Hyr3DVec3 value, Hyr3DVec3 *out)
{
    float length_squared;
    float inverse_length;
    if (out == NULL || !material_vec3_finite(value)) return 0;
    length_squared = material_dot(value, value);
    if (!material_finite(length_squared) || length_squared < 1.0e-16f)
        return 0;
    inverse_length = 1.0f / sqrtf(length_squared);
    *out = material_scale(value, inverse_length);
    return material_vec3_finite(*out);
}

static HyrRenderStatus material_add_direct_light(
    const Hyr3DMaterial *material,
    Hyr3DVec3 normal,
    Hyr3DVec3 view,
    const Hyr3DLight *light,
    Hyr3DVec3 *in_out)
{
    Hyr3DVec3 base_response;
    Hyr3DVec3 radiance;
    Hyr3DVec3 contribution;
    HyrRenderStatus status;

    status = hyr3d_ggx_lighting(normal, view, light->direction_to_light,
        material->base_color, material->roughness, material->metallic,
        &base_response);
    if (status != HYR_RENDER_OK) return status;
    radiance = material_scale(light->color, light->intensity);
    contribution = material_mul(base_response, radiance);

    if (material->clearcoat > 0.0f) {
        const Hyr3DVec3 coat_dielectric = {0.04f, 0.04f, 0.04f};
        Hyr3DVec3 coat_response;
        status = hyr3d_ggx_lighting(normal, view, light->direction_to_light,
            coat_dielectric, material->clearcoat_roughness, 0.0f,
            &coat_response);
        if (status != HYR_RENDER_OK) return status;
        contribution = material_add(contribution,
            material_scale(material_mul(coat_response, radiance),
                material->clearcoat));
    }

    *in_out = material_add(*in_out, contribution);
    if (!material_vec3_finite(*in_out)) return HYR_RENDER_OVERFLOW;
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_material_validate(const Hyr3DMaterial *material)
{
    if (material == NULL ||
        !material_vec3_in_range(material->base_color, 1.0f) ||
        !material_finite(material->opacity) ||
        material->opacity < 0.0f || material->opacity > 1.0f ||
        !material_finite(material->metallic) ||
        material->metallic < 0.0f || material->metallic > 1.0f ||
        !material_finite(material->roughness) ||
        material->roughness < HYR3D_MATERIAL_MIN_ROUGHNESS ||
        material->roughness > 1.0f ||
        !material_finite(material->ambient_occlusion) ||
        material->ambient_occlusion < 0.0f ||
        material->ambient_occlusion > 1.0f ||
        !material_vec3_in_range(material->emissive,
            HYR3D_MATERIAL_MAX_HDR_VALUE) ||
        !material_finite(material->clearcoat) ||
        material->clearcoat < 0.0f || material->clearcoat > 1.0f ||
        !material_finite(material->clearcoat_roughness) ||
        material->clearcoat_roughness < HYR3D_MATERIAL_MIN_ROUGHNESS ||
        material->clearcoat_roughness > 1.0f) {
        return HYR_RENDER_INVALID;
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_lighting_environment_validate(
    const Hyr3DLightingEnvironment *environment)
{
    uint32_t index;
    if (environment == NULL ||
        !material_vec3_finite(environment->camera_position) ||
        !material_vec3_in_range(environment->ambient_color,
            HYR3D_MATERIAL_MAX_HDR_VALUE) ||
        !material_finite(environment->ambient_intensity) ||
        environment->ambient_intensity < 0.0f ||
        environment->ambient_intensity > HYR3D_MATERIAL_MAX_HDR_VALUE ||
        !material_finite(environment->exposure) ||
        environment->exposure <= 0.0f || environment->exposure > 16.0f ||
        environment->light_count > HYR3D_MATERIAL_MAX_LIGHTS ||
        (environment->light_count != 0u && environment->lights == NULL)) {
        return HYR_RENDER_INVALID;
    }
    for (index = 0u; index < environment->light_count; ++index) {
        const Hyr3DLight *light = &environment->lights[index];
        Hyr3DVec3 normalized;
        if (!material_vec3_finite(light->direction_to_light) ||
            !material_normalize(light->direction_to_light, &normalized) ||
            !material_vec3_in_range(light->color,
                HYR3D_MATERIAL_MAX_HDR_VALUE) ||
            !material_finite(light->intensity) ||
            light->intensity < 0.0f ||
            light->intensity > HYR3D_MATERIAL_MAX_HDR_VALUE) {
            return HYR_RENDER_INVALID;
        }
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_material_evaluate(
    const Hyr3DMaterial *material,
    const Hyr3DFragment *fragment,
    const Hyr3DLightingEnvironment *environment,
    Hyr3DVec3 *out_linear_hdr)
{
    Hyr3DVec3 normal;
    Hyr3DVec3 view;
    Hyr3DVec3 ambient;
    Hyr3DVec3 output;
    uint32_t index;
    HyrRenderStatus status;

    if (fragment == NULL || out_linear_hdr == NULL ||
        hyr3d_material_validate(material) != HYR_RENDER_OK ||
        hyr3d_lighting_environment_validate(environment) != HYR_RENDER_OK ||
        !material_vec3_finite(fragment->world_position) ||
        !material_normalize(fragment->world_normal, &normal)) {
        return HYR_RENDER_INVALID;
    }
    if (!material_normalize(
            (Hyr3DVec3){
                environment->camera_position.x - fragment->world_position.x,
                environment->camera_position.y - fragment->world_position.y,
                environment->camera_position.z - fragment->world_position.z
            }, &view)) {
        return HYR_RENDER_INVALID;
    }

    ambient = material_scale(
        material_mul(material->base_color, environment->ambient_color),
        environment->ambient_intensity * material->ambient_occlusion *
            (1.0f - material->metallic));
    output = material_add(ambient, material->emissive);

    for (index = 0u; index < environment->light_count; ++index) {
        status = material_add_direct_light(material, normal, view,
            &environment->lights[index], &output);
        if (status != HYR_RENDER_OK) return status;
    }
    if (!material_vec3_finite(output)) return HYR_RENDER_OVERFLOW;

    *out_linear_hdr = output;
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_material_shade_argb(
    const Hyr3DMaterial *material,
    const Hyr3DFragment *fragment,
    const Hyr3DLightingEnvironment *environment,
    uint32_t *out_argb)
{
    Hyr3DVec3 hdr;
    uint32_t mapped;
    uint32_t alpha;
    HyrRenderStatus status;
    if (out_argb == NULL) return HYR_RENDER_INVALID;
    status = hyr3d_material_evaluate(material, fragment, environment, &hdr);
    if (status != HYR_RENDER_OK) return status;
    status = hyr3d_tonemap_aces(hdr, environment->exposure, &mapped);
    if (status != HYR_RENDER_OK) return status;
    alpha = (uint32_t)floorf(material_clamp01(material->opacity) * 255.0f + 0.5f);
    *out_argb = (mapped & UINT32_C(0x00ffffff)) | (alpha << 24u);
    return HYR_RENDER_OK;
}
