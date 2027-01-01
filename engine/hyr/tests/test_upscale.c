#include "hyr/hyr_upscale.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

static void test_nearest_keeps_sprite_blocks(void)
{
    const uint32_t input[4] = {
        UINT32_C(0xffff0000), UINT32_C(0xff00ff00),
        UINT32_C(0xff0000ff), UINT32_C(0xffffffff)
    };
    uint32_t output[16] = {0u};
    const HyrRenderTexture source = {input, sizeof(input), 2u, 2u, 2u};
    const HyrRenderSurface destination = {output, sizeof(output), 4u, 4u, 4u};
    assert(hyr2d_upscale(destination, &source, (Hyr2DRect){0, 0, 2, 2},
                         (Hyr2DRect){0, 0, 4, 4}, HYR_UPSCALE_NEAREST) == HYR_RENDER_OK);
    assert(output[0] == input[0]);
    assert(output[1] == input[0]);
    assert(output[2] == input[1]);
    assert(output[8] == input[2]);
    assert(output[10] == input[3]);
}

static void test_filter_catalogue_handles_alpha_and_solid_regions(void)
{
    const uint32_t input[4] = {
        UINT32_C(0x80336699), UINT32_C(0x80336699),
        UINT32_C(0x80336699), UINT32_C(0x80336699)
    };
    const HyrRenderTexture source = {input, sizeof(input), 2u, 2u, 2u};
    uint32_t output[64];
    const HyrUpscaleFilter filters[] = {
        HYR_UPSCALE_NEAREST, HYR_UPSCALE_BILINEAR,
        HYR_UPSCALE_MITCHELL, HYR_UPSCALE_LANCZOS3
    };
    size_t filter_index;
    for (filter_index = 0u; filter_index < sizeof(filters) / sizeof(filters[0]); ++filter_index) {
        size_t pixel_index;
        HyrRenderSurface destination = {output, sizeof(output), 8u, 8u, 8u};
        for (pixel_index = 0u; pixel_index < 64u; ++pixel_index) output[pixel_index] = 0u;
        assert(hyr2d_upscale(destination, &source, (Hyr2DRect){0, 0, 2, 2},
                             (Hyr2DRect){0, 0, 8, 8}, filters[filter_index]) == HYR_RENDER_OK);
        for (pixel_index = 0u; pixel_index < 64u; ++pixel_index) {
            const uint32_t pixel = output[pixel_index];
            assert((pixel >> 24) >= 127u && (pixel >> 24) <= 129u);
            assert(((pixel >> 16) & 255u) >= 50u && ((pixel >> 16) & 255u) <= 52u);
            assert(((pixel >> 8) & 255u) >= 101u && ((pixel >> 8) & 255u) <= 103u);
            assert((pixel & 255u) >= 152u && (pixel & 255u) <= 154u);
        }
    }
}

static void test_rejects_bad_rectangles_limits_and_buffers(void)
{
    const uint32_t input[4] = {UINT32_C(0xff123456), UINT32_C(0xff123456),
                               UINT32_C(0xff123456), UINT32_C(0xff123456)};
    uint32_t output[64] = {0u};
    const HyrRenderTexture source = {input, sizeof(input), 2u, 2u, 2u};
    HyrRenderSurface destination = {output, sizeof(output), 8u, 8u, 8u};
    assert(hyr2d_upscale(destination, &source, (Hyr2DRect){0, 0, 2, 2},
                         (Hyr2DRect){0, 0, 9, 9}, HYR_UPSCALE_LANCZOS3) == HYR_RENDER_INVALID);
    assert(hyr2d_upscale(destination, &source, (Hyr2DRect){-1, 0, 2, 2},
                         (Hyr2DRect){0, 0, 4, 4}, HYR_UPSCALE_LANCZOS3) == HYR_RENDER_INVALID);
    assert(hyr2d_upscale(destination, &source, (Hyr2DRect){0, 0, 2, 2},
                         (Hyr2DRect){-1, 0, 4, 4}, HYR_UPSCALE_LANCZOS3) == HYR_RENDER_INVALID);
    assert(hyr2d_upscale(destination, &source, (Hyr2DRect){0, 0, 2, 2},
                         (Hyr2DRect){0, 0, 4, 4}, (HyrUpscaleFilter)99) == HYR_RENDER_INVALID);
    {
        const HyrRenderTexture short_source = {input, sizeof(input) - 1u, 2u, 2u, 2u};
        assert(hyr2d_upscale(destination, &short_source, (Hyr2DRect){0, 0, 2, 2},
                             (Hyr2DRect){0, 0, 4, 4}, HYR_UPSCALE_BILINEAR) == HYR_RENDER_INVALID);
    }
    {
        const HyrRenderSurface short_destination = {output, sizeof(output) - 1u, 8u, 8u, 8u};
        assert(hyr2d_upscale(short_destination, &source, (Hyr2DRect){0, 0, 2, 2},
                             (Hyr2DRect){0, 0, 4, 4}, HYR_UPSCALE_BILINEAR) == HYR_RENDER_INVALID);
    }
    {
        uint32_t shared[20] = {0u};
        const HyrRenderTexture overlapping_source = {shared, 4u * sizeof(uint32_t), 2u, 2u, 2u};
        const HyrRenderSurface overlapping_destination = {
            shared + 2u, 16u * sizeof(uint32_t), 4u, 4u, 4u
        };
        assert(hyr2d_upscale(overlapping_destination, &overlapping_source,
                             (Hyr2DRect){0, 0, 2, 2}, (Hyr2DRect){0, 0, 4, 4},
                             HYR_UPSCALE_LANCZOS3) == HYR_RENDER_INVALID);
    }
}

int main(void)
{
    test_nearest_keeps_sprite_blocks();
    test_filter_catalogue_handles_alpha_and_solid_regions();
    test_rejects_bad_rectangles_limits_and_buffers();
    return 0;
}
