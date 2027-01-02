#include "hyr/hyr_material.h"

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

#define MATERIAL_Q8_ONE INT64_C(256)
#define MATERIAL_MAX_SCREEN_Q8 (INT32_C(32768) * INT32_C(256))
#define MATERIAL_MAX_DEPTH UINT32_C(0x00ffffff)

static int material_raster_finite(float value)
{
    return isfinite(value) != 0;
}

static int material_raster_clip_finite(const Hyr3DMaterialClipVertex *vertex)
{
    unsigned index;
    if (vertex == NULL ||
        !material_raster_finite(vertex->clip.x) ||
        !material_raster_finite(vertex->clip.y) ||
        !material_raster_finite(vertex->clip.z) ||
        !material_raster_finite(vertex->clip.w)) {
        return 0;
    }
    for (index = 0u; index < HYR3D_MATERIAL_VARYING_COUNT; ++index) {
        if (!material_raster_finite(vertex->attributes[index])) return 0;
    }
    return 1;
}

static float material_raster_clip_distance(
    const Hyr3DMaterialClipVertex *vertex,
    unsigned plane)
{
    switch (plane) {
    case 0u: return vertex->clip.x + vertex->clip.w;
    case 1u: return vertex->clip.w - vertex->clip.x;
    case 2u: return vertex->clip.y + vertex->clip.w;
    case 3u: return vertex->clip.w - vertex->clip.y;
    case 4u: return vertex->clip.z;
    default: return vertex->clip.w - vertex->clip.z;
    }
}

static Hyr3DMaterialClipVertex material_raster_clip_lerp(
    Hyr3DMaterialClipVertex left,
    Hyr3DMaterialClipVertex right,
    float amount)
{
    Hyr3DMaterialClipVertex result;
    unsigned index;
    result.clip.x = left.clip.x + (right.clip.x - left.clip.x) * amount;
    result.clip.y = left.clip.y + (right.clip.y - left.clip.y) * amount;
    result.clip.z = left.clip.z + (right.clip.z - left.clip.z) * amount;
    result.clip.w = left.clip.w + (right.clip.w - left.clip.w) * amount;
    for (index = 0u; index < HYR3D_MATERIAL_VARYING_COUNT; ++index) {
        result.attributes[index] = left.attributes[index] +
            (right.attributes[index] - left.attributes[index]) * amount;
    }
    return result;
}

HyrRenderStatus hyr3d_clip_material_triangle(
    const Hyr3DMaterialClipVertex triangle[3],
    Hyr3DMaterialClipVertex *out_vertices,
    size_t capacity,
    size_t *required)
{
    Hyr3DMaterialClipVertex first[HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY];
    Hyr3DMaterialClipVertex second[HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY];
    size_t count = 3u;
    unsigned index;

    if (triangle == NULL || required == NULL ||
        (out_vertices == NULL && capacity != 0u)) {
        return HYR_RENDER_INVALID;
    }
    for (index = 0u; index < 3u; ++index) {
        if (!material_raster_clip_finite(&triangle[index])) {
            return HYR_RENDER_INVALID;
        }
        first[index] = triangle[index];
    }

    for (unsigned plane = 0u; plane < 6u && count != 0u; ++plane) {
        size_t output_count = 0u;
        for (size_t current_index = 0u; current_index < count; ++current_index) {
            const size_t previous_index =
                (current_index + count - 1u) % count;
            const Hyr3DMaterialClipVertex *current = &first[current_index];
            const Hyr3DMaterialClipVertex *previous = &first[previous_index];
            const float current_distance =
                material_raster_clip_distance(current, plane);
            const float previous_distance =
                material_raster_clip_distance(previous, plane);
            const int current_inside = current_distance >= 0.0f;
            const int previous_inside = previous_distance >= 0.0f;

            if (!material_raster_finite(current_distance) ||
                !material_raster_finite(previous_distance)) {
                return HYR_RENDER_OVERFLOW;
            }
            if (current_inside != previous_inside) {
                const float denominator = previous_distance - current_distance;
                Hyr3DMaterialClipVertex intersection;
                if (fabsf(denominator) < 1.0e-20f ||
                    output_count >= HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY) {
                    return HYR_RENDER_OVERFLOW;
                }
                intersection = material_raster_clip_lerp(
                    *previous, *current, previous_distance / denominator);
                if (!material_raster_clip_finite(&intersection)) {
                    return HYR_RENDER_OVERFLOW;
                }
                second[output_count++] = intersection;
            }
            if (current_inside) {
                if (output_count >= HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY) {
                    return HYR_RENDER_OVERFLOW;
                }
                second[output_count++] = *current;
            }
        }
        count = output_count;
        if (count != 0u) {
            memcpy(first, second, count * sizeof(first[0]));
        }
    }

    *required = count;
    if (count > capacity) return HYR_RENDER_BUFFER_SMALL;
    if (count != 0u) {
        memcpy(out_vertices, first, count * sizeof(first[0]));
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_material_clip_to_raster_vertex(
    Hyr3DMaterialClipVertex clip_vertex,
    uint32_t width,
    uint32_t height,
    Hyr3DMaterialRasterVertex *out_vertex)
{
    float inverse_w;
    float ndc_x;
    float ndc_y;
    float ndc_z;
    float screen_x_q8;
    float screen_y_q8;
    float depth;
    unsigned index;

    if (out_vertex == NULL || width == 0u || height == 0u ||
        width > HYR_RENDER_MAX_DIMENSION ||
        height > HYR_RENDER_MAX_DIMENSION ||
        !material_raster_clip_finite(&clip_vertex) ||
        clip_vertex.clip.w <= 1.0e-8f) {
        return HYR_RENDER_INVALID;
    }

    inverse_w = 1.0f / clip_vertex.clip.w;
    ndc_x = clip_vertex.clip.x * inverse_w;
    ndc_y = clip_vertex.clip.y * inverse_w;
    ndc_z = clip_vertex.clip.z * inverse_w;
    if (!material_raster_finite(ndc_x) || !material_raster_finite(ndc_y) ||
        !material_raster_finite(ndc_z)) {
        return HYR_RENDER_OVERFLOW;
    }

    screen_x_q8 = (ndc_x * 0.5f + 0.5f) * (float)width *
        (float)MATERIAL_Q8_ONE;
    screen_y_q8 = (0.5f - ndc_y * 0.5f) * (float)height *
        (float)MATERIAL_Q8_ONE;
    if (!material_raster_finite(screen_x_q8) ||
        !material_raster_finite(screen_y_q8) ||
        screen_x_q8 < (float)INT32_MIN || screen_x_q8 > (float)INT32_MAX ||
        screen_y_q8 < (float)INT32_MIN || screen_y_q8 > (float)INT32_MAX ||
        fabsf(screen_x_q8) > (float)MATERIAL_MAX_SCREEN_Q8 ||
        fabsf(screen_y_q8) > (float)MATERIAL_MAX_SCREEN_Q8) {
        return HYR_RENDER_OVERFLOW;
    }

    depth = fminf(fmaxf(ndc_z, 0.0f), 1.0f) * (float)MATERIAL_MAX_DEPTH;
    if (!material_raster_finite(depth)) return HYR_RENDER_OVERFLOW;

    out_vertex->x_q8 = (int32_t)lroundf(screen_x_q8);
    out_vertex->y_q8 = (int32_t)lroundf(screen_y_q8);
    out_vertex->depth24 = (uint32_t)lroundf(depth);
    out_vertex->reciprocal_w = inverse_w;
    for (index = 0u; index < HYR3D_MATERIAL_VARYING_COUNT; ++index) {
        out_vertex->attributes[index] = clip_vertex.attributes[index];
    }
    return HYR_RENDER_OK;
}

static int material_raster_top_left(
    const Hyr3DMaterialRasterVertex *a,
    const Hyr3DMaterialRasterVertex *b)
{
    const int64_t delta_x = (int64_t)b->x_q8 - a->x_q8;
    const int64_t delta_y = (int64_t)b->y_q8 - a->y_q8;
    return delta_y < 0 || (delta_y == 0 && delta_x > 0);
}

static int64_t material_raster_edge(
    const Hyr3DMaterialRasterVertex *a,
    const Hyr3DMaterialRasterVertex *b,
    int64_t x,
    int64_t y)
{
    return ((int64_t)b->x_q8 - a->x_q8) * (y - a->y_q8) -
        ((int64_t)b->y_q8 - a->y_q8) * (x - a->x_q8);
}

static HyrRenderStatus material_raster_interpolate(
    const Hyr3DMaterialRasterVertex *a,
    const Hyr3DMaterialRasterVertex *b,
    const Hyr3DMaterialRasterVertex *c,
    double weight_a,
    double weight_b,
    double weight_c,
    Hyr3DFragment *out_fragment)
{
    const double reciprocal =
        weight_a * (double)a->reciprocal_w +
        weight_b * (double)b->reciprocal_w +
        weight_c * (double)c->reciprocal_w;
    Hyr3DVec3 position;
    Hyr3DVec3 normal;
    double values[HYR3D_MATERIAL_VARYING_COUNT] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

    if (out_fragment == NULL || !isfinite(reciprocal) || reciprocal <= 1.0e-30) {
        return HYR_RENDER_INVALID;
    }
    for (unsigned index = 0u; index < HYR3D_MATERIAL_VARYING_COUNT; ++index) {
        values[index] =
            weight_a * (double)a->reciprocal_w * (double)a->attributes[index] +
            weight_b * (double)b->reciprocal_w * (double)b->attributes[index] +
            weight_c * (double)c->reciprocal_w * (double)c->attributes[index];
        values[index] /= reciprocal;
        if (!isfinite(values[index]) || fabs(values[index]) > (double)FLT_MAX) {
            return HYR_RENDER_OVERFLOW;
        }
    }

    position = (Hyr3DVec3){
        (float)values[0], (float)values[1], (float)values[2]
    };
    normal = (Hyr3DVec3){
        (float)values[3], (float)values[4], (float)values[5]
    };
    out_fragment->world_position = position;
    out_fragment->world_normal = normal;
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_raster_triangle_material(
    Hyr3DTarget target,
    Hyr3DMaterialRasterVertex a,
    Hyr3DMaterialRasterVertex b,
    Hyr3DMaterialRasterVertex c,
    const Hyr3DMaterial *material,
    const Hyr3DLightingEnvironment *environment)
{
    size_t required_pixels;
    int64_t area;
    int64_t min_x, min_y, max_x, max_y;

    if (target.color_argb == NULL || target.depth24 == NULL ||
        target.width == 0u || target.height == 0u ||
        target.width > HYR_RENDER_MAX_DIMENSION ||
        target.height > HYR_RENDER_MAX_DIMENSION ||
        target.pitch_pixels < target.width ||
        (size_t)target.pitch_pixels > SIZE_MAX / (size_t)target.height ||
        hyr3d_material_validate(material) != HYR_RENDER_OK ||
        hyr3d_lighting_environment_validate(environment) != HYR_RENDER_OK) {
        return HYR_RENDER_INVALID;
    }
    required_pixels = (size_t)target.pitch_pixels * (size_t)target.height;
    if (required_pixels > target.color_bytes / sizeof(uint32_t) ||
        required_pixels > target.depth_bytes / sizeof(uint32_t)) {
        return HYR_RENDER_INVALID;
    }

    {
        const Hyr3DMaterialRasterVertex vertices[3] = {a, b, c};
        for (unsigned vertex_index = 0u; vertex_index < 3u; ++vertex_index) {
            const Hyr3DMaterialRasterVertex *vertex = &vertices[vertex_index];
            if (vertex->depth24 > MATERIAL_MAX_DEPTH ||
                !material_raster_finite(vertex->reciprocal_w) ||
                vertex->reciprocal_w <= 0.0f ||
                llabs((long long)vertex->x_q8) > MATERIAL_MAX_SCREEN_Q8 ||
                llabs((long long)vertex->y_q8) > MATERIAL_MAX_SCREEN_Q8) {
                return HYR_RENDER_INVALID;
            }
            for (unsigned attribute = 0u;
                 attribute < HYR3D_MATERIAL_VARYING_COUNT; ++attribute) {
                if (!material_raster_finite(vertex->attributes[attribute])) {
                    return HYR_RENDER_INVALID;
                }
            }
        }
    }

    area = material_raster_edge(&a, &b, c.x_q8, c.y_q8);
    if (area == 0) return HYR_RENDER_OK;
    if (area < 0) {
        Hyr3DMaterialRasterVertex temporary = b;
        b = c;
        c = temporary;
        area = -area;
    }

    min_x = a.x_q8;
    if (b.x_q8 < min_x) min_x = b.x_q8;
    if (c.x_q8 < min_x) min_x = c.x_q8;
    min_y = a.y_q8;
    if (b.y_q8 < min_y) min_y = b.y_q8;
    if (c.y_q8 < min_y) min_y = c.y_q8;
    max_x = a.x_q8;
    if (b.x_q8 > max_x) max_x = b.x_q8;
    if (c.x_q8 > max_x) max_x = c.x_q8;
    max_y = a.y_q8;
    if (b.y_q8 > max_y) max_y = b.y_q8;
    if (c.y_q8 > max_y) max_y = c.y_q8;

    {
        int64_t x_min = min_x / MATERIAL_Q8_ONE;
        int64_t y_min = min_y / MATERIAL_Q8_ONE;
        int64_t x_max = max_x / MATERIAL_Q8_ONE;
        int64_t y_max = max_y / MATERIAL_Q8_ONE;

        if (x_min < 0) x_min = 0;
        if (y_min < 0) y_min = 0;
        if (x_max >= target.width) x_max = (int64_t)target.width - 1;
        if (y_max >= target.height) y_max = (int64_t)target.height - 1;
        if (x_min > x_max || y_min > y_max) return HYR_RENDER_OK;

        for (int64_t y = y_min; y <= y_max; ++y) {
            for (int64_t x = x_min; x <= x_max; ++x) {
                const int64_t pixel_x = x * MATERIAL_Q8_ONE + 128;
                const int64_t pixel_y = y * MATERIAL_Q8_ONE + 128;
                const int64_t edge_ab = material_raster_edge(&a, &b, pixel_x, pixel_y);
                const int64_t edge_bc = material_raster_edge(&b, &c, pixel_x, pixel_y);
                const int64_t edge_ca = material_raster_edge(&c, &a, pixel_x, pixel_y);
                if ((edge_ab > 0 ||
                        (edge_ab == 0 && material_raster_top_left(&a, &b))) &&
                    (edge_bc > 0 ||
                        (edge_bc == 0 && material_raster_top_left(&b, &c))) &&
                    (edge_ca > 0 ||
                        (edge_ca == 0 && material_raster_top_left(&c, &a)))) {
                    const double weight_a = (double)edge_bc / (double)area;
                    const double weight_b = (double)edge_ca / (double)area;
                    const double weight_c = (double)edge_ab / (double)area;
                    const double depth =
                        weight_a * (double)a.depth24 +
                        weight_b * (double)b.depth24 +
                        weight_c * (double)c.depth24;
                    const uint32_t pixel_depth = (uint32_t)
                        floor(fmin(fmax(depth, 0.0), (double)MATERIAL_MAX_DEPTH) + 0.5);
                    const size_t offset =
                        (size_t)y * (size_t)target.pitch_pixels + (size_t)x;

                    if (pixel_depth > target.depth24[offset]) {
                        Hyr3DFragment fragment;
                        uint32_t color;
                        HyrRenderStatus status = material_raster_interpolate(
                            &a, &b, &c, weight_a, weight_b, weight_c, &fragment);
                        if (status != HYR_RENDER_OK) return status;
                        status = hyr3d_material_shade_argb(
                            material, &fragment, environment, &color);
                        if (status != HYR_RENDER_OK) return status;
                        target.depth24[offset] = pixel_depth;
                        target.color_argb[offset] = color;
                    }
                }
            }
        }
    }
    return HYR_RENDER_OK;
}
