#include "hyr/hyr_render_plus.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static Hyr3DMaterial make_material(void)
{
    Hyr3DMaterial material = {0};
    material.base_color = (Hyr3DVec3){0.42f, 0.28f, 0.16f};
    material.opacity = 1.0f;
    material.metallic = 0.78f;
    material.roughness = 0.32f;
    material.ambient_occlusion = 0.82f;
    material.emissive = (Hyr3DVec3){0.0f, 0.0f, 0.0f};
    material.clearcoat = 0.18f;
    material.clearcoat_roughness = 0.12f;
    return material;
}

static Hyr3DLightingEnvironment make_environment(const Hyr3DLight *lights,
                                                  uint32_t light_count)
{
    Hyr3DLightingEnvironment environment = {0};
    environment.camera_position = (Hyr3DVec3){0.0f, 2.0f, 5.0f};
    environment.ambient_color = (Hyr3DVec3){0.20f, 0.24f, 0.31f};
    environment.ambient_intensity = 0.65f;
    environment.exposure = 1.0f;
    environment.lights = lights;
    environment.light_count = light_count;
    return environment;
}

static Hyr3DFragment make_fragment(void)
{
    Hyr3DFragment fragment = {0};
    fragment.world_position = (Hyr3DVec3){0.0f, 0.0f, 0.0f};
    fragment.world_normal = (Hyr3DVec3){0.0f, 1.0f, 0.0f};
    return fragment;
}

static void test_material_validation(void)
{
    Hyr3DMaterial material = make_material();
    assert(hyr3d_material_validate(&material) == HYR_RENDER_OK);
    material.roughness = 0.01f;
    assert(hyr3d_material_validate(&material) == HYR_RENDER_INVALID);
    material = make_material();
    material.metallic = 1.01f;
    assert(hyr3d_material_validate(&material) == HYR_RENDER_INVALID);
    material = make_material();
    material.opacity = NAN;
    assert(hyr3d_material_validate(&material) == HYR_RENDER_INVALID);
    material = make_material();
    material.emissive.x = -0.1f;
    assert(hyr3d_material_validate(&material) == HYR_RENDER_INVALID);
}

static void test_environment_validation(void)
{
    Hyr3DLight light = {
        {0.0f, 1.0f, 0.0f}, {1.0f, 0.86f, 0.70f}, 3.5f
    };
    Hyr3DLightingEnvironment environment = make_environment(&light, 1u);
    assert(hyr3d_lighting_environment_validate(&environment) == HYR_RENDER_OK);
    environment.light_count = HYR3D_MATERIAL_MAX_LIGHTS + 1u;
    assert(hyr3d_lighting_environment_validate(&environment) == HYR_RENDER_INVALID);
    environment = make_environment(&light, 1u);
    light.intensity = -1.0f;
    assert(hyr3d_lighting_environment_validate(&environment) == HYR_RENDER_INVALID);
    environment = make_environment(NULL, 0u);
    assert(hyr3d_lighting_environment_validate(&environment) == HYR_RENDER_OK);
}

static void test_multilight_pbr_and_surface_layers(void)
{
    const Hyr3DLight lights[3] = {
        {{-0.35f, 0.82f, 0.44f}, {1.0f, 0.78f, 0.54f}, 3.8f},
        {{0.75f, 0.30f, 0.55f}, {0.32f, 0.52f, 1.0f}, 1.4f},
        {{0.10f, 0.95f, -0.22f}, {1.0f, 0.24f, 0.10f}, 2.1f}
    };
    Hyr3DMaterial material = make_material();
    Hyr3DFragment fragment = make_fragment();
    Hyr3DLightingEnvironment environment = make_environment(lights, 3u);
    Hyr3DVec3 base_lighting;
    Hyr3DVec3 no_coat;
    Hyr3DVec3 no_emission;
    Hyr3DVec3 dark_ambient;
    uint32_t argb = 0u;

    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &base_lighting) == HYR_RENDER_OK);
    assert(base_lighting.x >= 0.0f && base_lighting.y >= 0.0f &&
        base_lighting.z >= 0.0f);

    material.clearcoat = 0.0f;
    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &no_coat) == HYR_RENDER_OK);
    assert(fabsf(base_lighting.x - no_coat.x) +
        fabsf(base_lighting.y - no_coat.y) +
        fabsf(base_lighting.z - no_coat.z) > 1.0e-5f);

    material = make_material();
    material.emissive = (Hyr3DVec3){1.8f, 0.15f, 0.04f};
    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &base_lighting) == HYR_RENDER_OK);
    material.emissive = (Hyr3DVec3){0.0f, 0.0f, 0.0f};
    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &no_emission) == HYR_RENDER_OK);
    assert(base_lighting.x > no_emission.x + 1.0f);

    material = make_material();
    environment.ambient_intensity = 0.0f;
    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &dark_ambient) == HYR_RENDER_OK);
    environment.ambient_intensity = 0.65f;
    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &base_lighting) == HYR_RENDER_OK);
    assert(base_lighting.x > dark_ambient.x);

    assert(hyr3d_material_shade_argb(&material, &fragment, &environment,
        &argb) == HYR_RENDER_OK);
    assert((argb >> 24u) == 255u);
    material.opacity = 0.5f;
    assert(hyr3d_material_shade_argb(&material, &fragment, &environment,
        &argb) == HYR_RENDER_OK);
    assert((argb >> 24u) >= 127u && (argb >> 24u) <= 128u);
}

static void test_invalid_surface_inputs_fail_closed(void)
{
    Hyr3DLight light = {
        {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 1.0f
    };
    Hyr3DMaterial material = make_material();
    Hyr3DFragment fragment = make_fragment();
    Hyr3DLightingEnvironment environment = make_environment(&light, 1u);
    Hyr3DVec3 output = {99.0f, 99.0f, 99.0f};

    fragment.world_normal = (Hyr3DVec3){0.0f, 0.0f, 0.0f};
    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &output) == HYR_RENDER_INVALID);
    assert(output.x == 99.0f && output.y == 99.0f && output.z == 99.0f);
    fragment = make_fragment();
    fragment.world_position.x = INFINITY;
    assert(hyr3d_material_evaluate(&material, &fragment, &environment,
        &output) == HYR_RENDER_INVALID);
}

int main(void)
{
    test_material_validation();
    test_environment_validation();
    test_multilight_pbr_and_surface_layers();
    test_invalid_surface_inputs_fail_closed();
    puts("HYR material pipeline tests: PASS");
    return 0;
}
