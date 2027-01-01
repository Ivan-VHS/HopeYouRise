#ifndef HYR_UPSCALE_H
#define HYR_UPSCALE_H

#include "hyr_render_plus.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_UPSCALE_MAX_FACTOR 4u

typedef enum HyrUpscaleFilter {
    HYR_UPSCALE_NEAREST = 0,
    HYR_UPSCALE_BILINEAR,
    HYR_UPSCALE_MITCHELL,
    HYR_UPSCALE_LANCZOS3
} HyrUpscaleFilter;

/*
 * Enlarge an ARGB8888 source rectangle into a caller-owned destination.
 *
 * Source and destination buffers must not alias. The source rectangle must
 * be fully contained by the texture and the destination rectangle by the
 * surface. Both scale axes are bounded to [1x, HYR_UPSCALE_MAX_FACTOR].
 * Lanczos3 and Mitchell sample in linear-light, premultiplied-alpha space.
 * The CPU implementation is deterministic in its inputs and has no model,
 * network, GPU or third-party runtime dependency.
 */
HyrRenderStatus hyr2d_upscale(
    HyrRenderSurface destination,
    const HyrRenderTexture *source,
    Hyr2DRect source_rect,
    Hyr2DRect destination_rect,
    HyrUpscaleFilter filter
);

#ifdef __cplusplus
}
#endif

#endif
