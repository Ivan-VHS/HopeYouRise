#include "hyr/hyr_material.h"

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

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

static int material_vec4_finite(Hyr3DVec4 value)
{
    return material_finite(value.x) && material_finite(value.y) &&
        material_finite(value.z) && material_finite(value.w);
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

static HyrRenderStatus material_evaluate_unchecked(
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

HyrRenderStatus hyr3d_material_evaluate(
    const Hyr3DMaterial *material,
    const Hyr3DFragment *fragment,
    const Hyr3DLightingEnvironment *environment,
    Hyr3DVec3 *out_linear_hdr)
{
    if (out_linear_hdr == NULL ||
        hyr3d_material_validate(material) != HYR_RENDER_OK ||
        hyr3d_lighting_environment_validate(environment) != HYR_RENDER_OK) {
        return HYR_RENDER_INVALID;
    }
    return material_evaluate_unchecked(material, fragment, environment,
        out_linear_hdr);
}


static HyrRenderStatus material_shade_unchecked(
    const Hyr3DMaterial *material,
    const Hyr3DFragment *fragment,
    const Hyr3DLightingEnvironment *environment,
    uint32_t *out_argb)
{
    Hyr3DVec3 hdr;
    uint32_t mapped;
    uint32_t alpha;
    HyrRenderStatus status;
    status = material_evaluate_unchecked(material, fragment, environment, &hdr);
    if (status != HYR_RENDER_OK) return status;
    status = hyr3d_tonemap_aces(hdr, environment->exposure, &mapped);
    if (status != HYR_RENDER_OK) return status;
    alpha = (uint32_t)floorf(material_clamp01(material->opacity) * 255.0f + 0.5f);
    *out_argb = (mapped & UINT32_C(0x00ffffff)) | (alpha << 24u);
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_material_shade_argb(
    const Hyr3DMaterial *material,
    const Hyr3DFragment *fragment,
    const Hyr3DLightingEnvironment *environment,
    uint32_t *out_argb)
{
    if (out_argb == NULL ||
        hyr3d_material_validate(material) != HYR_RENDER_OK ||
        hyr3d_lighting_environment_validate(environment) != HYR_RENDER_OK) {
        return HYR_RENDER_INVALID;
    }
    return material_shade_unchecked(material, fragment, environment, out_argb);
}

#define HYR3D_MATERIAL_Q8_ONE 256
#define HYR3D_MATERIAL_DEPTH_MAX UINT32_C(0x00ffffff)

static float material_clip_distance(Hyr3DMaterialClipVertex vertex,
    unsigned plane)
{
    switch (plane) {
        case 0u: return vertex.clip.x + vertex.clip.w;
        case 1u: return vertex.clip.w - vertex.clip.x;
        case 2u: return vertex.clip.y + vertex.clip.w;
        case 3u: return vertex.clip.w - vertex.clip.y;
        case 4u: return vertex.clip.z;
        default: return vertex.clip.w - vertex.clip.z;
    }
}

static Hyr3DMaterialClipVertex material_clip_lerp(
    Hyr3DMaterialClipVertex a,
    Hyr3DMaterialClipVertex b,
    float amount)
{
    Hyr3DMaterialClipVertex result;
    result.clip.x = a.clip.x + (b.clip.x - a.clip.x) * amount;
    result.clip.y = a.clip.y + (b.clip.y - a.clip.y) * amount;
    result.clip.z = a.clip.z + (b.clip.z - a.clip.z) * amount;
    result.clip.w = a.clip.w + (b.clip.w - a.clip.w) * amount;
    for (unsigned index = 0u; index < HYR3D_MATERIAL_VARYING_COUNT; ++index) {
        result.attributes[index] =
            a.attributes[index] +
            (b.attributes[index] - a.attributes[index]) * amount;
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

    if (triangle == NULL || required == NULL ||
        (out_vertices == NULL && capacity != 0u)) return HYR_RENDER_INVALID;
    for (unsigned vertex = 0u; vertex < 3u; ++vertex) {
        if (!material_vec4_finite(triangle[vertex].clip)) return HYR_RENDER_INVALID;
        for (unsigned attribute = 0u;
             attribute < HYR3D_MATERIAL_VARYING_COUNT; ++attribute) {
            if (!material_finite(triangle[vertex].attributes[attribute]))
                return HYR_RENDER_INVALID;
        }
        first[vertex] = triangle[vertex];
    }

    for (unsigned plane = 0u; plane < 6u && count != 0u; ++plane) {
        size_t output_count = 0u;
        for (size_t vertex = 0u; vertex < count; ++vertex) {
            Hyr3DMaterialClipVertex current = first[vertex];
            Hyr3DMaterialClipVertex previous =
                first[(vertex + count - 1u) % count];
            float current_distance = material_clip_distance(current, plane);
            float previous_distance = material_clip_distance(previous, plane);
            int current_inside;
            int previous_inside;

            if (!material_finite(current_distance) ||
                !material_finite(previous_distance)) return HYR_RENDER_OVERFLOW;
            current_inside = current_distance >= 0.0f;
            previous_inside = previous_distance >= 0.0f;
            if (current_inside != previous_inside) {
                float denominator = previous_distance - current_distance;
                if (fabsf(denominator) < 1.0e-20f ||
                    output_count >= HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY)
                    return HYR_RENDER_OVERFLOW;
                second[output_count] = material_clip_lerp(
                    previous, current, previous_distance / denominator);
                if (!material_vec4_finite(second[output_count].clip))
                    return HYR_RENDER_OVERFLOW;
                for (unsigned attribute = 0u;
                     attribute < HYR3D_MATERIAL_VARYING_COUNT; ++attribute) {
                    if (!material_finite(second[output_count].attributes[attribute]))
                        return HYR_RENDER_OVERFLOW;
                }
                ++output_count;
            }
            if (current_inside) {
                if (output_count >= HYR3D_MATERIAL_CLIP_VERTEX_CAPACITY)
                    return HYR_RENDER_OVERFLOW;
                second[output_count++] = current;
            }
        }
        count = output_count;
        memcpy(first, second, count * sizeof(first[0]));
    }

    *required = count;
    if (count > capacity) return HYR_RENDER_BUFFER_SMALL;
    if (count != 0u)
        memcpy(out_vertices, first, count * sizeof(first[0]));
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_material_clip_to_raster_vertex(
    Hyr3DMaterialClipVertex clip_vertex,
    uint32_t width,
    uint32_t height,
    Hyr3DMaterialRasterVertex *out_vertex)
{
    float inverse_w;
    float ndc_x, ndc_y, ndc_z;
    float screen_x, screen_y;
    if (out_vertex == NULL || width == 0u || height == 0u ||
        width > HYR_RENDER_MAX_DIMENSION || height > HYR_RENDER_MAX_DIMENSION ||
        !material_vec4_finite(clip_vertex.clip) || clip_vertex.clip.w <= 1.0e-8f) {
        return HYR_RENDER_INVALID;
    }
    for (unsigned attribute = 0u;
         attribute < HYR3D_MATERIAL_VARYING_COUNT; ++attribute) {
        if (!material_finite(clip_vertex.attributes[attribute]))
            return HYR_RENDER_INVALID;
    }
    inverse_w = 1.0f / clip_vertex.clip.w;
    ndc_x = clip_vertex.clip.x * inverse_w;
    ndc_y = clip_vertex.clip.y * inverse_w;
    ndc_z = clip_vertex.clip.z * inverse_w;
    if (!material_finite(inverse_w) || !material_finite(ndc_x) ||
        !material_finite(ndc_y) || !material_finite(ndc_z) ||
        ndc_z < -1.0e-5f || ndc_z > 1.00001f) {
        return HYR_RENDER_OVERFLOW;
    }
    if (ndc_z < 0.0f) ndc_z = 0.0f;
    if (ndc_z > 1.0f) ndc_z = 1.0f;
    screen_x = (ndc_x * 0.5f + 0.5f) * (float)width;
    screen_y = (0.5f - ndc_y * 0.5f) * (float)height;
    if (!material_finite(screen_x) || !material_finite(screen_y) ||
        fabsf(screen_x) > (float)HYR_RENDER_MAX_DIMENSION * 2.0f ||
        fabsf(screen_y) > (float)HYR_RENDER_MAX_DIMENSION * 2.0f) {
        return HYR_RENDER_OVERFLOW;
    }
    out_vertex->x_q8 = (int32_t)lroundf(screen_x * (float)HYR3D_MATERIAL_Q8_ONE);
    out_vertex->y_q8 = (int32_t)lroundf(screen_y * (float)HYR3D_MATERIAL_Q8_ONE);
    out_vertex->depth24 = (uint32_t)floorf(
        ndc_z * (float)HYR3D_MATERIAL_DEPTH_MAX + 0.5f);
    out_vertex->reciprocal_w = inverse_w;
    memcpy(out_vertex->attributes, clip_vertex.attributes,
        sizeof(out_vertex->attributes));
    return HYR_RENDER_OK;
}

static int64_t material_edge(
    Hyr3DMaterialRasterVertex a,
    Hyr3DMaterialRasterVertex b,
    int64_t x,
    int64_t y)
{
    return ((int64_t)b.x_q8 - a.x_q8) * (y - a.y_q8) -
        ((int64_t)b.y_q8 - a.y_q8) * (x - a.x_q8);
}

static int material_top_left(
    Hyr3DMaterialRasterVertex a,
    Hyr3DMaterialRasterVertex b)
{
    int64_t dx = (int64_t)b.x_q8 - a.x_q8;
    int64_t dy = (int64_t)b.y_q8 - a.y_q8;
    return dy < 0 || (dy == 0 && dx > 0);
}

static HyrRenderStatus material_interpolate_fragment(
    Hyr3DMaterialRasterVertex a,
    Hyr3DMaterialRasterVertex b,
    Hyr3DMaterialRasterVertex c,
    double wa,
    double wb,
    double wc,
    Hyr3DFragment *out_fragment)
{
    double denominator =
        wa * (double)a.reciprocal_w +
        wb * (double)b.reciprocal_w +
        wc * (double)c.reciprocal_w;
    double values[HYR3D_MATERIAL_VARYING_COUNT] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    if (out_fragment == NULL || !isfinite(denominator) || denominator <= 1.0e-30)
        return HYR_RENDER_INVALID;

    for (unsigned attribute = 0u;
         attribute < HYR3D_MATERIAL_VARYING_COUNT; ++attribute) {
        values[attribute] =
            (wa * (double)a.reciprocal_w * (double)a.attributes[attribute] +
             wb * (double)b.reciprocal_w * (double)b.attributes[attribute] +
             wc * (double)c.reciprocal_w * (double)c.attributes[attribute]) /
            denominator;
        if (!isfinite(values[attribute]) || fabs(values[attribute]) > FLT_MAX)
            return HYR_RENDER_OVERFLOW;
    }
    out_fragment->world_position = (Hyr3DVec3){
        (float)values[0], (float)values[1], (float)values[2]
    };
    out_fragment->world_normal = (Hyr3DVec3){
        (float)values[3], (float)values[4], (float)values[5]
    };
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
    int64_t minimum_x, minimum_y, maximum_x, maximum_y;
    HyrRenderStatus status;

    if (target.color_argb == NULL || target.depth24 == NULL ||
        target.width == 0u || target.height == 0u ||
        target.width > HYR_RENDER_MAX_DIMENSION ||
        target.height > HYR_RENDER_MAX_DIMENSION ||
        target.pitch_pixels < target.width ||
        (size_t)target.pitch_pixels > SIZE_MAX / target.height ||
        hyr3d_material_validate(material) != HYR_RENDER_OK ||
        hyr3d_lighting_environment_validate(environment) != HYR_RENDER_OK) {
        return HYR_RENDER_INVALID;
    }
    required_pixels = (size_t)target.pitch_pixels * (size_t)target.height;
    if (required_pixels > target.color_bytes / sizeof(uint32_t) ||
        required_pixels > target.depth_bytes / sizeof(uint32_t)) {
        return HYR_RENDER_INVALID;
    }

#define HYR3D_VALIDATE_MATERIAL_VERTEX(v)     do {         if ((v).depth24 > HYR3D_MATERIAL_DEPTH_MAX ||             !material_finite((v).reciprocal_w) || (v).reciprocal_w <= 0.0f ||             llabs((long long)(v).x_q8) >                 (long long)HYR_RENDER_MAX_DIMENSION * HYR3D_MATERIAL_Q8_ONE * 2LL ||             llabs((long long)(v).y_q8) >                 (long long)HYR_RENDER_MAX_DIMENSION * HYR3D_MATERIAL_Q8_ONE * 2LL)             return HYR_RENDER_INVALID;         for (unsigned attribute = 0u;              attribute < HYR3D_MATERIAL_VARYING_COUNT; ++attribute) {             if (!material_finite((v).attributes[attribute]))                 return HYR_RENDER_INVALID;         }     } while (0)
    HYR3D_VALIDATE_MATERIAL_VERTEX(a);
    HYR3D_VALIDATE_MATERIAL_VERTEX(b);
    HYR3D_VALIDATE_MATERIAL_VERTEX(c);
#undef HYR3D_VALIDATE_MATERIAL_VERTEX

    area = material_edge(a, b, c.x_q8, c.y_q8);
    if (area == 0) return HYR_RENDER_OK;
    if (area < 0) {
        Hyr3DMaterialRasterVertex temporary = b;
        b = c;
        c = temporary;
        area = -area;
    }

    minimum_x = a.x_q8;
    if (b.x_q8 < minimum_x) minimum_x = b.x_q8;
    if (c.x_q8 < minimum_x) minimum_x = c.x_q8;
    minimum_y = a.y_q8;
    if (b.y_q8 < minimum_y) minimum_y = b.y_q8;
    if (c.y_q8 < minimum_y) minimum_y = c.y_q8;
    maximum_x = a.x_q8;
    if (b.x_q8 > maximum_x) maximum_x = b.x_q8;
    if (c.x_q8 > maximum_x) maximum_x = c.x_q8;
    maximum_y = a.y_q8;
    if (b.y_q8 > maximum_y) maximum_y = b.y_q8;
    if (c.y_q8 > maximum_y) maximum_y = c.y_q8;

    {
        int64_t x0 = minimum_x / HYR3D_MATERIAL_Q8_ONE;
        int64_t y0 = minimum_y / HYR3D_MATERIAL_Q8_ONE;
        int64_t x1 = maximum_x / HYR3D_MATERIAL_Q8_ONE;
        int64_t y1 = maximum_y / HYR3D_MATERIAL_Q8_ONE;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= target.width) x1 = (int64_t)target.width - 1;
        if (y1 >= target.height) y1 = (int64_t)target.height - 1;
        if (x0 > x1 || y0 > y1) return HYR_RENDER_OK;

        for (int64_t y = y0; y <= y1; ++y) {
            for (int64_t x = x0; x <= x1; ++x) {
                const int64_t px = x * HYR3D_MATERIAL_Q8_ONE + 128;
                const int64_t py = y * HYR3D_MATERIAL_Q8_ONE + 128;
                const int64_t edge0 = material_edge(a, b, px, py);
                const int64_t edge1 = material_edge(b, c, px, py);
                const int64_t edge2 = material_edge(c, a, px, py);
                if ((edge0 > 0 || (edge0 == 0 && material_top_left(a, b))) &&
                    (edge1 > 0 || (edge1 == 0 && material_top_left(b, c))) &&
                    (edge2 > 0 || (edge2 == 0 && material_top_left(c, a)))) {
                    const double wa = (double)edge1 / (double)area;
                    const double wb = (double)edge2 / (double)area;
                    const double wc = (double)edge0 / (double)area;
                    const double depth =
                        wa * (double)a.depth24 +
                        wb * (double)b.depth24 +
                        wc * (double)c.depth24;
                    const uint32_t depth24 = (uint32_t)(
                        depth < 0.0 ? 0.0 :
                        (depth > 16777215.0 ? 16777215.0 : floor(depth + 0.5)));
                    const size_t offset =
                        (size_t)y * target.pitch_pixels + (size_t)x;
                    if (depth24 > target.depth24[offset]) {
                        Hyr3DFragment fragment;
                        uint32_t argb;
                        status = material_interpolate_fragment(a, b, c,
                            wa, wb, wc, &fragment);
                        if (status != HYR_RENDER_OK) return status;
                        status = material_shade_unchecked(material, &fragment,
                            environment, &argb);
                        if (status != HYR_RENDER_OK) return status;
                        target.depth24[offset] = depth24;
                        target.color_argb[offset] = argb;
                    }
                }
            }
        }
    }
    return HYR_RENDER_OK;
}

