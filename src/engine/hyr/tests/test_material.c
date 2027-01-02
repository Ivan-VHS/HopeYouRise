#include "hyr/hyr_material.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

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

static void test_perspective_correct_per_pixel_pbr_raster(void)
{
    Hyr3DLight lights[2] = {
        {{0.0f, 0.0f, 1.0f}, {1.0f, 0.82f, 0.62f}, 4.5f},
        {{-0.6f, 0.7f, 0.4f}, {0.32f, 0.52f, 1.0f}, 2.0f}
    };
    Hyr3DMaterial material = make_material();
    Hyr3DLightingEnvironment environment = make_environment(lights, 2u);
    Hyr3DMaterialClipVertex input[3] = {
        {{-0.82f, -0.78f, 0.45f, 1.0f},
            {-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
        {{0.82f, -0.78f, 0.45f, 1.0f},
            {1.0f, 0.0f, 0.0f, 0.8f, 0.0f, 0.6f}},
        {{0.0f, 0.84f, 0.45f, 1.0f},
            {0.0f, 1.0f, 0.0f, 0.0f, 0.8f, 0.6f}}
    };
    Hyr3DMaterialClipVertex clipped[HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY];
    Hyr3DMaterialRasterVertex raster[HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY];
    uint32_t first_color[64u * 64u];
    uint32_t second_color[64u * 64u];
    uint32_t first_depth[64u * 64u];
    uint32_t second_depth[64u * 64u];
    Hyr3DTarget first_target = {
        first_color, first_depth, sizeof(first_color), sizeof(first_depth),
        64u, 64u, 64u
    };
    Hyr3DTarget second_target = {
        second_color, second_depth, sizeof(second_color), sizeof(second_depth),
        64u, 64u, 64u
    };
    size_t required = 0u;
    size_t covered = 0u;
    size_t unique_count = 0u;
    uint32_t unique_colors[128];
    unsigned index;

    material.base_color = (Hyr3DVec3){0.78f, 0.52f, 0.17f};
    material.metallic = 0.96f;
    material.roughness = 0.14f;
    material.clearcoat = 0.42f;
    material.clearcoat_roughness = 0.09f;
    environment.camera_position = (Hyr3DVec3){0.0f, 0.0f, 3.0f};
    environment.ambient_color = (Hyr3DVec3){0.16f, 0.19f, 0.26f};
    environment.ambient_intensity = 0.28f;

    memset(first_color, 0, sizeof(first_color));
    memset(second_color, 0, sizeof(second_color));
    memset(first_depth, 0, sizeof(first_depth));
    memset(second_depth, 0, sizeof(second_depth));

    assert(hyr3d_clip_material_triangle(input, clipped,
        HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY, &required) == HYR_RENDER_OK);
    assert(required == 3u);
    for (index = 0u; index < required; ++index) {
        assert(hyr3d_material_clip_to_raster_vertex(clipped[index],
            64u, 64u, &raster[index]) == HYR_RENDER_OK);
    }
    assert(hyr3d_raster_triangle_material(first_target,
        raster[0], raster[1], raster[2], &material, &environment) == HYR_RENDER_OK);

    for (index = 0u; index < 64u * 64u; ++index) {
        size_t color_index;
        int seen = 0;
        if (first_depth[index] == 0u) continue;
        ++covered;
        for (color_index = 0u; color_index < unique_count; ++color_index) {
            if (unique_colors[color_index] == first_color[index]) {
                seen = 1;
                break;
            }
        }
        if (seen == 0 && unique_count <
            sizeof(unique_colors) / sizeof(unique_colors[0])) {
            unique_colors[unique_count++] = first_color[index];
        }
    }
    assert(covered > 500u);
    assert(unique_count > 12u);

    for (index = 0u; index < 3u; ++index) {
        input[index].attributes[3] = 0.0f;
        input[index].attributes[4] = 0.0f;
        input[index].attributes[5] = 1.0f;
    }
    assert(hyr3d_clip_material_triangle(input, clipped,
        HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY, &required) == HYR_RENDER_OK);
    for (index = 0u; index < required; ++index) {
        assert(hyr3d_material_clip_to_raster_vertex(clipped[index],
            64u, 64u, &raster[index]) == HYR_RENDER_OK);
    }
    assert(hyr3d_raster_triangle_material(second_target,
        raster[0], raster[1], raster[2], &material, &environment) == HYR_RENDER_OK);
    assert(memcmp(first_color, second_color, sizeof(first_color)) != 0);

    input[1].attributes[4] = INFINITY;
    assert(hyr3d_clip_material_triangle(input, clipped,
        HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY, &required) == HYR_RENDER_INVALID);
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
    test_perspective_correct_per_pixel_pbr_raster();
    test_invalid_surface_inputs_fail_closed();
    puts("HYR material pipeline tests: PASS");
    return 0;
}
