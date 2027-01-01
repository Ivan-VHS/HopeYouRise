#include "hyr/hyr_upscale.h"

#include <math.h>
#include <stdint.h>

static int upscale_surface_valid(const HyrRenderSurface *surface)
{
    size_t pixels;
    if (surface == NULL || surface->pixels == NULL ||
        surface->width == 0u || surface->height == 0u ||
        surface->width > HYR_RENDER_MAX_DIMENSION ||
        surface->height > HYR_RENDER_MAX_DIMENSION ||
        surface->pitch_pixels < surface->width) {
        return 0;
    }
    if ((size_t)surface->pitch_pixels > SIZE_MAX / (size_t)surface->height) {
        return 0;
    }
    pixels = (size_t)surface->pitch_pixels * (size_t)surface->height;
    return pixels <= surface->buffer_bytes / sizeof(uint32_t);
}

static int upscale_texture_valid(const HyrRenderTexture *texture)
{
    size_t pixels;
    if (texture == NULL || texture->pixels == NULL ||
        texture->width == 0u || texture->height == 0u ||
        texture->width > HYR_RENDER_MAX_DIMENSION ||
        texture->height > HYR_RENDER_MAX_DIMENSION ||
        texture->pitch_pixels < texture->width) {
        return 0;
    }
    if ((size_t)texture->pitch_pixels > SIZE_MAX / (size_t)texture->height) {
        return 0;
    }
    pixels = (size_t)texture->pitch_pixels * (size_t)texture->height;
    return pixels <= texture->buffer_bytes / sizeof(uint32_t);
}

static int buffers_overlap(const void *a, size_t a_bytes,
                           const void *b, size_t b_bytes)
{
    const uintptr_t a_begin = (uintptr_t)a;
    const uintptr_t b_begin = (uintptr_t)b;
    uintptr_t a_end;
    uintptr_t b_end;
    if (a_bytes > UINTPTR_MAX - a_begin || b_bytes > UINTPTR_MAX - b_begin) return 1;
    a_end = a_begin + a_bytes;
    b_end = b_begin + b_bytes;
    return a_begin < b_end && b_begin < a_end;
}

static int rect_inside(Hyr2DRect rect, uint32_t width, uint32_t height)
{
    int64_t right;
    int64_t bottom;
    if (rect.x < 0 || rect.y < 0 || rect.width <= 0 || rect.height <= 0) {
        return 0;
    }
    right = (int64_t)rect.x + (int64_t)rect.width;
    bottom = (int64_t)rect.y + (int64_t)rect.height;
    return right <= (int64_t)width && bottom <= (int64_t)height;
}

static float clamp_unit(float value)
{
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static float srgb_to_linear(float value)
{
    return value <= 0.04045f ? value / 12.92f :
        powf((value + 0.055f) / 1.055f, 2.4f);
}

static float linear_to_srgb(float value)
{
    value = clamp_unit(value);
    return value <= 0.0031308f ? value * 12.92f :
        1.055f * powf(value, 1.0f / 2.4f) - 0.055f;
}

static uint32_t to_byte(float value)
{
    float scaled = clamp_unit(value) * 255.0f;
    return (uint32_t)floorf(scaled + 0.5f);
}

static float channel(uint32_t pixel, unsigned shift)
{
    return (float)((pixel >> shift) & UINT32_C(255)) / 255.0f;
}

static float mitchell_weight(float value)
{
    const float b = 1.0f / 3.0f;
    const float c = 1.0f / 3.0f;
    const float x = fabsf(value);
    const float x2 = x * x;
    const float x3 = x2 * x;
    if (x < 1.0f) {
        return ((12.0f - 9.0f * b - 6.0f * c) * x3 +
                (-18.0f + 12.0f * b + 6.0f * c) * x2 +
                (6.0f - 2.0f * b)) / 6.0f;
    }
    if (x < 2.0f) {
        return ((-b - 6.0f * c) * x3 +
                (6.0f * b + 30.0f * c) * x2 +
                (-12.0f * b - 48.0f * c) * x +
                (8.0f * b + 24.0f * c)) / 6.0f;
    }
    return 0.0f;
}

static float sinc_weight(float value)
{
    const float pi = 3.14159265358979323846f;
    const float x = fabsf(value);
    float first;
    float second;
    if (x < 1.0e-6f) return 1.0f;
    if (x >= 3.0f) return 0.0f;
    first = sinf(pi * value) / (pi * value);
    second = sinf(pi * value / 3.0f) / (pi * value / 3.0f);
    return first * second;
}

static uint32_t source_pixel(const HyrRenderTexture *source,
                             Hyr2DRect rect, int x, int y)
{
    const int min_x = rect.x;
    const int min_y = rect.y;
    const int max_x = rect.x + rect.width - 1;
    const int max_y = rect.y + rect.height - 1;
    size_t offset;
    if (x < min_x) x = min_x;
    if (x > max_x) x = max_x;
    if (y < min_y) y = min_y;
    if (y > max_y) y = max_y;
    offset = (size_t)y * (size_t)source->pitch_pixels + (size_t)x;
    return source->pixels[offset];
}

static uint32_t sample_filtered(const HyrRenderTexture *source,
                                Hyr2DRect rect, float x, float y,
                                HyrUpscaleFilter filter)
{
    const int base_x = (int)floorf(x);
    const int base_y = (int)floorf(y);
    const int first = filter == HYR_UPSCALE_MITCHELL ? -1 : -2;
    const int last = filter == HYR_UPSCALE_MITCHELL ? 2 : 3;
    float red = 0.0f;
    float green = 0.0f;
    float blue = 0.0f;
    float alpha = 0.0f;
    float weight_sum = 0.0f;
    int sample_y;

    for (sample_y = first; sample_y <= last; ++sample_y) {
        const int py = base_y + sample_y;
        const float dy = y - (float)py;
        const float wy = filter == HYR_UPSCALE_MITCHELL ?
            mitchell_weight(dy) : sinc_weight(dy);
        int sample_x;
        if (wy == 0.0f) continue;
        for (sample_x = first; sample_x <= last; ++sample_x) {
            const int px = base_x + sample_x;
            const float dx = x - (float)px;
            const float wx = filter == HYR_UPSCALE_MITCHELL ?
                mitchell_weight(dx) : sinc_weight(dx);
            const float weight = wx * wy;
            const uint32_t pixel = source_pixel(source, rect, px, py);
            const float a = channel(pixel, 24u);
            if (weight == 0.0f) continue;
            red += srgb_to_linear(channel(pixel, 16u)) * a * weight;
            green += srgb_to_linear(channel(pixel, 8u)) * a * weight;
            blue += srgb_to_linear(channel(pixel, 0u)) * a * weight;
            alpha += a * weight;
            weight_sum += weight;
        }
    }

    if (fabsf(weight_sum) < 1.0e-6f) return 0u;
    alpha /= weight_sum;
    if (alpha <= 1.0e-6f) return 0u;
    red = linear_to_srgb(red / (alpha * weight_sum));
    green = linear_to_srgb(green / (alpha * weight_sum));
    blue = linear_to_srgb(blue / (alpha * weight_sum));
    alpha = clamp_unit(alpha);
    return (to_byte(alpha) << 24) |
           (to_byte(red) << 16) |
           (to_byte(green) << 8) |
           to_byte(blue);
}

static uint32_t sample_bilinear(const HyrRenderTexture *source,
                                Hyr2DRect rect, float x, float y)
{
    const int x0 = (int)floorf(x);
    const int y0 = (int)floorf(y);
    const float fx = x - (float)x0;
    const float fy = y - (float)y0;
    const uint32_t p00 = source_pixel(source, rect, x0, y0);
    const uint32_t p10 = source_pixel(source, rect, x0 + 1, y0);
    const uint32_t p01 = source_pixel(source, rect, x0, y0 + 1);
    const uint32_t p11 = source_pixel(source, rect, x0 + 1, y0 + 1);
    const float weights[4] = {
        (1.0f - fx) * (1.0f - fy), fx * (1.0f - fy),
        (1.0f - fx) * fy, fx * fy
    };
    const uint32_t pixels[4] = {p00, p10, p01, p11};
    float red = 0.0f;
    float green = 0.0f;
    float blue = 0.0f;
    float alpha = 0.0f;
    unsigned i;
    for (i = 0u; i < 4u; ++i) {
        const float a = channel(pixels[i], 24u);
        red += srgb_to_linear(channel(pixels[i], 16u)) * a * weights[i];
        green += srgb_to_linear(channel(pixels[i], 8u)) * a * weights[i];
        blue += srgb_to_linear(channel(pixels[i], 0u)) * a * weights[i];
        alpha += a * weights[i];
    }
    if (alpha <= 1.0e-6f) return 0u;
    return (to_byte(alpha) << 24) |
           (to_byte(linear_to_srgb(red / alpha)) << 16) |
           (to_byte(linear_to_srgb(green / alpha)) << 8) |
           to_byte(linear_to_srgb(blue / alpha));
}

static uint32_t sample_nearest(const HyrRenderTexture *source,
                               Hyr2DRect rect, float x, float y)
{
    return source_pixel(source, rect,
                        (int)floorf(x + 0.5f),
                        (int)floorf(y + 0.5f));
}

HyrRenderStatus hyr2d_upscale(HyrRenderSurface destination,
                              const HyrRenderTexture *source,
                              Hyr2DRect source_rect,
                              Hyr2DRect destination_rect,
                              HyrUpscaleFilter filter)
{
    uint32_t y;
    if (!upscale_surface_valid(&destination) ||
        !upscale_texture_valid(source) ||
        !rect_inside(source_rect, source->width, source->height) ||
        !rect_inside(destination_rect, destination.width, destination.height) ||
        buffers_overlap(destination.pixels, destination.buffer_bytes,
                        source->pixels, source->buffer_bytes) ||
        (unsigned)filter > (unsigned)HYR_UPSCALE_LANCZOS3) {
        return HYR_RENDER_INVALID;
    }
    if (destination_rect.width < source_rect.width ||
        destination_rect.height < source_rect.height ||
        (uint64_t)(uint32_t)destination_rect.width >
            (uint64_t)(uint32_t)source_rect.width * HYR_UPSCALE_MAX_FACTOR ||
        (uint64_t)(uint32_t)destination_rect.height >
            (uint64_t)(uint32_t)source_rect.height * HYR_UPSCALE_MAX_FACTOR) {
        return HYR_RENDER_INVALID;
    }

    for (y = 0u; y < (uint32_t)destination_rect.height; ++y) {
        uint32_t x;
        const float source_y = (float)source_rect.y +
            (((float)y + 0.5f) * (float)source_rect.height /
             (float)destination_rect.height) - 0.5f;
        for (x = 0u; x < (uint32_t)destination_rect.width; ++x) {
            const float source_x = (float)source_rect.x +
                (((float)x + 0.5f) * (float)source_rect.width /
                 (float)destination_rect.width) - 0.5f;
            uint32_t pixel;
            if (filter == HYR_UPSCALE_NEAREST) {
                pixel = sample_nearest(source, source_rect, source_x, source_y);
            } else if (filter == HYR_UPSCALE_BILINEAR) {
                pixel = sample_bilinear(source, source_rect, source_x, source_y);
            } else {
                pixel = sample_filtered(source, source_rect, source_x, source_y, filter);
            }
            destination.pixels[
                (size_t)((uint32_t)destination_rect.y + y) *
                (size_t)destination.pitch_pixels +
                (size_t)((uint32_t)destination_rect.x + x)
            ] = pixel;
        }
    }
    return HYR_RENDER_OK;
}
