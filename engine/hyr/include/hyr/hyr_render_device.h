#ifndef HYR_RENDER_DEVICE_H
#define HYR_RENDER_DEVICE_H

#include "hyr/hyr_scene3d.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_RENDER_PROVIDER_ABI 1u
#define HYR_RENDER_MAX_WIDTH 16384u
#define HYR_RENDER_MAX_HEIGHT 16384u
#define HYR_RENDER_MAX_VERTICES 1048576u
#define HYR_RENDER_MAX_INDICES 3145728u
#define HYR_RENDER_MAX_DRAWS 65536u
#define HYR_RENDER_MAX_MATERIALS HYR_SCENE3D_MAX_MATERIALS

typedef enum HyrRenderBackend {
    HYR_RENDER_BACKEND_VULKAN = 1,
    HYR_RENDER_BACKEND_WEBGPU = 2
} HyrRenderBackend;

typedef enum HyrRenderDeviceStatus {
    HYR_RENDER_DEVICE_OK = 0,
    HYR_RENDER_DEVICE_INVALID,
    HYR_RENDER_DEVICE_UNSUPPORTED,
    HYR_RENDER_DEVICE_OUT_OF_MEMORY,
    HYR_RENDER_DEVICE_LOST,
    HYR_RENDER_DEVICE_BACKEND_ERROR
} HyrRenderDeviceStatus;

typedef enum HyrRenderDeviceState {
    HYR_RENDER_DEVICE_CLOSED = 0,
    HYR_RENDER_DEVICE_OPEN,
    HYR_RENDER_DEVICE_LOST_STATE
} HyrRenderDeviceState;

typedef enum HyrRenderCapability {
    HYR_RENDER_CAP_3D = UINT64_C(1) << 0,
    HYR_RENDER_CAP_DEPTH_TEST = UINT64_C(1) << 1,
    HYR_RENDER_CAP_TEXTURES = UINT64_C(1) << 2,
    HYR_RENDER_CAP_PBR_METALLIC_ROUGHNESS = UINT64_C(1) << 3,
    HYR_RENDER_CAP_MSAA = UINT64_C(1) << 4,
    HYR_RENDER_CAP_HDR = UINT64_C(1) << 5,
    HYR_RENDER_CAP_TIMESTAMP_QUERIES = UINT64_C(1) << 6
} HyrRenderCapability;

typedef struct HyrRenderDeviceConfig {
    uint32_t width;
    uint32_t height;
    uint32_t frames_in_flight;
    uint32_t color_format;
    uint64_t required_capabilities;
} HyrRenderDeviceConfig;

typedef struct HyrRenderVertex {
    float position[3];
    float normal[3];
    float uv[2];
    float color_rgba[4];
} HyrRenderVertex;

typedef struct HyrRenderDraw {
    uint32_t first_index;
    uint32_t index_count;
    uint32_t material_index;
    uint32_t flags;
    uint64_t object_id;
    float model_matrix[16];
} HyrRenderDraw;

typedef struct HyrRenderFrameV1 {
    uint64_t frame_id;
    float view_projection[16];
    float camera_position[3];
    float exposure;
    float clear_color_rgba[4];
    const HyrRenderVertex *vertices;
    uint32_t vertex_count;
    const uint32_t *indices;
    uint32_t index_count;
    const HyrScene3DMaterial *materials;
    uint32_t material_count;
    const HyrRenderDraw *draws;
    uint32_t draw_count;
} HyrRenderFrameV1;

typedef struct HyrRenderDeviceProviderV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    HyrRenderBackend backend;
    uint64_t capabilities;
    const char *provider_name;
    HyrRenderDeviceStatus (*create)(
        void *provider_context,
        const HyrRenderDeviceConfig *config,
        void **out_device);
    void (*destroy)(void *device);
    HyrRenderDeviceStatus (*resize)(void *device, uint32_t width, uint32_t height);
    HyrRenderDeviceStatus (*begin_frame)(void *device, uint64_t frame_id);
    HyrRenderDeviceStatus (*submit)(
        void *device, const HyrRenderFrameV1 *frame);
    void (*abort_frame)(void *device);
    HyrRenderDeviceStatus (*present)(void *device);
} HyrRenderDeviceProviderV1;

typedef struct HyrRenderDevice {
    const HyrRenderDeviceProviderV1 *provider;
    void *native_device;
    HyrRenderDeviceConfig config;
    uint64_t surface_generation;
    uint64_t submitted_frames;
    HyrRenderDeviceState state;
} HyrRenderDevice;

/* Provider table and provider_context must outlive the open device.
 * Vulkan/WebGPU implementations are separate host/provider modules; the
 * engine never creates a window, surface, instance, adapter or socket itself. */
void hyr_render_device_init(HyrRenderDevice *device);
HyrRenderDeviceStatus hyr_render_frame_validate(const HyrRenderFrameV1 *frame);
HyrRenderDeviceStatus hyr_render_device_open(
    HyrRenderDevice *device,
    const HyrRenderDeviceProviderV1 *provider,
    void *provider_context,
    const HyrRenderDeviceConfig *config);
void hyr_render_device_close(HyrRenderDevice *device);
HyrRenderDeviceStatus hyr_render_device_resize(
    HyrRenderDevice *device, uint32_t width, uint32_t height);
HyrRenderDeviceStatus hyr_render_device_render(
    HyrRenderDevice *device, const HyrRenderFrameV1 *frame);

#ifdef __cplusplus
}
#endif
#endif
