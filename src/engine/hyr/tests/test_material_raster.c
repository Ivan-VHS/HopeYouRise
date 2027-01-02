#include "hyr/hyr_material.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Hyr3DLightingEnvironment make_environment(void)
{
    static const Hyr3DLight lights[3] = {
        {{-0.35f, 0.82f, 0.44f}, {1.0f, 0.78f, 0.56f}, 3.2f},
        {{0.72f, 0.34f, 0.58f}, {0.34f, 0.52f, 1.0f}, 1.4f},
        {{0.12f, 0.48f, -0.90f}, {0.60f, 0.74f, 1.0f}, 1.8f}
    };
    Hyr3DLightingEnvironment environment = {0};
    environment.camera_position = (Hyr3DVec3){0.0f, 0.0f, 3.0f};
    environment.ambient_color = (Hyr3DVec3){0.20f, 0.25f, 0.34f};
    environment.ambient_intensity = 0.38f;
    environment.exposure = 1.15f;
    environment.lights = lights;
    environment.light_count = 3u;
    return environment;
}

static Hyr3DMaterial make_gold(void)
{
    Hyr3DMaterial material = {0};
    material.base_color = (Hyr3DVec3){0.78f, 0.52f, 0.16f};
    material.opacity = 1.0f;
    material.metallic = 0.94f;
    material.roughness = 0.19f;
    material.ambient_occlusion = 0.96f;
    material.emissive = (Hyr3DVec3){0.0f, 0.0f, 0.0f};
    material.clearcoat = 0.34f;
    material.clearcoat_roughness = 0.11f;
    return material;
}

static void make_triangle(Hyr3DMaterialClipVertex triangle[3])
{
    memset(triangle, 0, 3u * sizeof(triangle[0]));

    triangle[0].clip = (Hyr3DVec4){-0.86f, -0.82f, 0.46f, 1.0f};
    triangle[0].attributes[0] = -1.0f;
    triangle[0].attributes[1] = -1.0f;
    triangle[0].attributes[2] = 0.0f;
    triangle[0].attributes[3] = -0.72f;
    triangle[0].attributes[4] = -0.06f;
    triangle[0].attributes[5] = 0.69f;

    triangle[1].clip = (Hyr3DVec4){0.86f, -0.82f, 0.46f, 1.0f};
    triangle[1].attributes[0] = 1.0f;
    triangle[1].attributes[1] = -1.0f;
    triangle[1].attributes[2] = 0.0f;
    triangle[1].attributes[3] = 0.72f;
    triangle[1].attributes[4] = -0.06f;
    triangle[1].attributes[5] = 0.69f;

    triangle[2].clip = (Hyr3DVec4){0.04f, 0.88f, 0.46f, 1.0f};
    triangle[2].attributes[0] = 0.0f;
    triangle[2].attributes[1] = 1.0f;
    triangle[2].attributes[2] = 0.0f;
    triangle[2].attributes[3] = 0.02f;
    triangle[2].attributes[4] = 0.82f;
    triangle[2].attributes[5] = 0.58f;
}

static void test_material_clip_and_capacity(void)
{
    Hyr3DMaterialClipVertex triangle[3];
    Hyr3DMaterialClipVertex clipped[HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY];
    size_t required = 0u;

    make_triangle(triangle);
    triangle[0].clip.x = -2.0f;
    assert(hyr3d_clip_material_triangle(triangle, clipped,
        HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY, &required) == HYR_RENDER_OK);
    assert(required >= 3u && required <= HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY);

    for (size_t index = 0u; index < required; ++index) {
        assert(clipped[index].clip.x + clipped[index].clip.w >= -1.0e-5f);
        assert(clipped[index].clip.w - clipped[index].clip.x >= -1.0e-5f);
        assert(clipped[index].clip.y + clipped[index].clip.w >= -1.0e-5f);
        assert(clipped[index].clip.w - clipped[index].clip.y >= -1.0e-5f);
        assert(clipped[index].clip.z >= -1.0e-5f);
        assert(clipped[index].clip.w - clipped[index].clip.z >= -1.0e-5f);
    }

    assert(hyr3d_clip_material_triangle(triangle, NULL, 0u, &required)
        == HYR_RENDER_BUFFER_SMALL);
    assert(required >= 3u);

    triangle[1].attributes[4] = NAN;
    assert(hyr3d_clip_material_triangle(triangle, clipped,
        HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY, &required) == HYR_RENDER_INVALID);
}

static size_t count_drawn_pixels(const uint32_t *color, const uint32_t *depth,
    size_t count)
{
    size_t drawn = 0u;
    for (size_t index = 0u; index < count; ++index) {
        if (color[index] != 0u && depth[index] != 0u) ++drawn;
    }
    return drawn;
}

static void test_per_pixel_material_response(void)
{
    Hyr3DMaterialClipVertex triangle[3];
    Hyr3DMaterialClipVertex clipped[HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY];
    Hyr3DMaterialRasterVertex raster[HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY];
    Hyr3DMaterial material = make_gold();
    Hyr3DLightingEnvironment environment = make_environment();
    uint32_t color[64u * 64u];
    uint32_t depth[64u * 64u];
    Hyr3DTarget target = {
        color, depth, sizeof(color), sizeof(depth), 64u, 64u, 64u
    };
    size_t clipped_count = 0u;
    size_t drawn;

    memset(color, 0, sizeof(color));
    memset(depth, 0, sizeof(depth));
    make_triangle(triangle);

    assert(hyr3d_clip_material_triangle(triangle, clipped,
        HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY, &clipped_count) == HYR_RENDER_OK);
    assert(clipped_count == 3u);

    for (size_t index = 0u; index < clipped_count; ++index) {
        assert(hyr3d_material_clip_to_raster_vertex(clipped[index],
            target.width, target.height, &raster[index]) == HYR_RENDER_OK);
    }

    for (size_t index = 1u; index + 1u < clipped_count; ++index) {
        assert(hyr3d_raster_triangle_material(target, raster[0], raster[index],
            raster[index + 1u], &material, &environment) == HYR_RENDER_OK);
    }

    drawn = count_drawn_pixels(color, depth, 64u * 64u);
    assert(drawn > 700u);
    assert(color[32u * 64u + 26u] != 0u);
    assert(color[32u * 64u + 39u] != 0u);
    assert(color[32u * 64u + 26u] != color[32u * 64u + 39u]);

    {
        uint32_t near_depth = 0u;
        size_t sample = 32u * 64u + 32u;
        near_depth = depth[sample];
        assert(near_depth != 0u);

        for (size_t index = 0u; index < clipped_count; ++index) {
            raster[index].depth24 = raster[index].depth24 / 2u;
        }
        assert(hyr3d_raster_triangle_material(target, raster[0], raster[1],
            raster[2], &material, &environment) == HYR_RENDER_OK);
        assert(depth[sample] == near_depth);
    }
}

static void test_material_raster_rejects_invalid_surface_without_write(void)
{
    Hyr3DMaterialClipVertex triangle[3];
    Hyr3DMaterialRasterVertex raster[3];
    Hyr3DMaterial material = make_gold();
    Hyr3DLightingEnvironment environment = make_environment();
    uint32_t color[32u * 32u];
    uint32_t depth[32u * 32u];
    Hyr3DTarget target = {
        color, depth, sizeof(color), sizeof(depth), 32u, 32u, 32u
    };
    size_t count = 0u;

    memset(color, 0, sizeof(color));
    memset(depth, 0, sizeof(depth));
    make_triangle(triangle);
    assert(hyr3d_clip_material_triangle(triangle, triangle,
        HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY, &count) == HYR_RENDER_OK);
    assert(count == 3u);
    for (size_t index = 0u; index < count; ++index) {
        assert(hyr3d_material_clip_to_raster_vertex(triangle[index],
            target.width, target.height, &raster[index]) == HYR_RENDER_OK);
    }

    material.roughness = NAN;
    assert(hyr3d_raster_triangle_material(target, raster[0], raster[1],
        raster[2], &material, &environment) == HYR_RENDER_INVALID);
    assert(count_drawn_pixels(color, depth, 32u * 32u) == 0u);
}

int main(void)
{
    test_material_clip_and_capacity();
    test_per_pixel_material_response();
    test_material_raster_rejects_invalid_surface_without_write();
    puts("HYR perspective-correct per-pixel material raster tests: PASS");
    return 0;
}
