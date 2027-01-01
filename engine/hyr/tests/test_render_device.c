#include "hyr/hyr_render_device.h"

#include <assert.h>
#include <string.h>

typedef struct FakeDevice {
    uint32_t creates;
    uint32_t destroys;
    uint32_t resizes;
    uint32_t begins;
    uint32_t submits;
    uint32_t aborts;
    uint32_t presents;
    int lose_on_submit;
} FakeDevice;

static HyrRenderDeviceStatus fake_create(
    void *context, const HyrRenderDeviceConfig *config, void **out_device) {
    FakeDevice *fake = (FakeDevice *)context;
    assert(config->width == 1280u);
    ++fake->creates;
    *out_device = context;
    return HYR_RENDER_DEVICE_OK;
}
static void fake_destroy(void *device) {
    ++((FakeDevice *)device)->destroys;
}
static HyrRenderDeviceStatus fake_resize(void *device, uint32_t width, uint32_t height) {
    FakeDevice *fake = (FakeDevice *)device;
    assert(width > 0u && height > 0u);
    ++fake->resizes;
    return HYR_RENDER_DEVICE_OK;
}
static HyrRenderDeviceStatus fake_begin(void *device, uint64_t frame_id) {
    assert(frame_id != 0u);
    ++((FakeDevice *)device)->begins;
    return HYR_RENDER_DEVICE_OK;
}
static HyrRenderDeviceStatus fake_submit(void *device, const HyrRenderFrameV1 *frame) {
    FakeDevice *fake = (FakeDevice *)device;
    assert(frame->draw_count == 1u);
    ++fake->submits;
    return fake->lose_on_submit ? HYR_RENDER_DEVICE_LOST : HYR_RENDER_DEVICE_OK;
}
static void fake_abort(void *device) {
    ++((FakeDevice *)device)->aborts;
}
static HyrRenderDeviceStatus fake_present(void *device) {
    ++((FakeDevice *)device)->presents;
    return HYR_RENDER_DEVICE_OK;
}

static void identity(float matrix[16]) {
    uint32_t index;
    for (index = 0u; index < 16u; ++index) matrix[index] = 0.0f;
    matrix[0] = 1.0f;
    matrix[5] = 1.0f;
    matrix[10] = 1.0f;
    matrix[15] = 1.0f;
}

static void make_frame(
    HyrRenderFrameV1 *frame,
    HyrRenderVertex vertices[3],
    uint32_t indices[3],
    HyrScene3DMaterial *material,
    HyrRenderDraw *draw) {
    memset(frame, 0, sizeof(*frame));
    memset(vertices, 0, sizeof(HyrRenderVertex) * 3u);
    memset(material, 0, sizeof(*material));
    memset(draw, 0, sizeof(*draw));
    frame->frame_id = 1u;
    identity(frame->view_projection);
    frame->exposure = 1.0f;
    frame->clear_color_rgba[3] = 1.0f;
    frame->vertices = vertices;
    frame->vertex_count = 3u;
    frame->indices = indices;
    frame->index_count = 3u;
    frame->materials = material;
    frame->material_count = 1u;
    frame->draws = draw;
    frame->draw_count = 1u;
    vertices[0].color_rgba[3] = 1.0f;
    vertices[1].color_rgba[3] = 1.0f;
    vertices[2].color_rgba[3] = 1.0f;
    vertices[0].normal[2] = 1.0f;
    vertices[1].normal[2] = 1.0f;
    vertices[2].normal[2] = 1.0f;
    indices[0] = 0u;
    indices[1] = 1u;
    indices[2] = 2u;
    material->base_color_rgba[0] = 1.0f;
    material->base_color_rgba[1] = 1.0f;
    material->base_color_rgba[2] = 1.0f;
    material->base_color_rgba[3] = 1.0f;
    material->roughness = 1.0f;
    material->normal_scale = 1.0f;
    draw->index_count = 3u;
    draw->material_index = 0u;
    draw->object_id = 44u;
    identity(draw->model_matrix);
}

int main(void) {
    FakeDevice fake = {0};
    HyrRenderDeviceProviderV1 provider = {
        HYR_RENDER_PROVIDER_ABI,
        (uint32_t)sizeof(HyrRenderDeviceProviderV1),
        HYR_RENDER_BACKEND_VULKAN,
        HYR_RENDER_CAP_3D | HYR_RENDER_CAP_DEPTH_TEST |
            HYR_RENDER_CAP_TEXTURES | HYR_RENDER_CAP_PBR_METALLIC_ROUGHNESS,
        "fake-vulkan-provider",
        fake_create,
        fake_destroy,
        fake_resize,
        fake_begin,
        fake_submit,
        fake_abort,
        fake_present
    };
    HyrRenderDeviceConfig config = {
        1280u, 720u, 2u, 1u,
        HYR_RENDER_CAP_3D | HYR_RENDER_CAP_TEXTURES
    };
    HyrRenderDevice device;
    HyrRenderFrameV1 frame;
    HyrRenderVertex vertices[3];
    uint32_t indices[3];
    HyrScene3DMaterial material;
    HyrRenderDraw draw;

    hyr_render_device_init(&device);
    assert(hyr_render_device_open(&device, &provider, &fake, &config) ==
        HYR_RENDER_DEVICE_OK);
    assert(device.state == HYR_RENDER_DEVICE_OPEN);
    assert(hyr_render_device_resize(&device, 1920u, 1080u) == HYR_RENDER_DEVICE_OK);
    assert(device.surface_generation == 2u);
    make_frame(&frame, vertices, indices, &material, &draw);
    assert(hyr_render_frame_validate(&frame) == HYR_RENDER_DEVICE_OK);
    assert(hyr_render_device_render(&device, &frame) == HYR_RENDER_DEVICE_OK);
    assert(device.submitted_frames == 1u);
    assert(fake.begins == 1u && fake.submits == 1u && fake.presents == 1u);

    indices[2] = 99u;
    assert(hyr_render_device_render(&device, &frame) == HYR_RENDER_DEVICE_INVALID);
    assert(fake.begins == 1u);
    indices[2] = 2u;

    fake.lose_on_submit = 1;
    frame.frame_id = 2u;
    assert(hyr_render_device_render(&device, &frame) == HYR_RENDER_DEVICE_LOST);
    assert(device.state == HYR_RENDER_DEVICE_LOST_STATE);
    assert(fake.aborts == 1u && fake.presents == 1u);
    assert(hyr_render_device_render(&device, &frame) == HYR_RENDER_DEVICE_INVALID);
    hyr_render_device_close(&device);
    assert(device.state == HYR_RENDER_DEVICE_CLOSED);
    assert(fake.destroys == 1u);

    config.required_capabilities = HYR_RENDER_CAP_HDR;
    assert(hyr_render_device_open(&device, &provider, &fake, &config) ==
        HYR_RENDER_DEVICE_UNSUPPORTED);
    return 0;
}
