#include "hyr/hyr_render_device.h"

#include <math.h>
#include <string.h>

static int finite_value(float value) {
    return isfinite(value) != 0;
}

static int matrix_valid(const float matrix[16]) {
    uint32_t index;
    for (index = 0u; index < 16u; ++index) {
        if (!finite_value(matrix[index])) return 0;
    }
    return 1;
}

static int material_valid(const HyrScene3DMaterial *material) {
    uint32_t index;
    for (index = 0u; index < 4u; ++index) {
        if (!finite_value(material->base_color_rgba[index]) ||
            material->base_color_rgba[index] < 0.0f ||
            material->base_color_rgba[index] > 1.0f) return 0;
    }
    for (index = 0u; index < 3u; ++index) {
        if (!finite_value(material->emissive_rgb[index]) ||
            material->emissive_rgb[index] < 0.0f) return 0;
    }
    return finite_value(material->metallic) &&
        finite_value(material->roughness) &&
        finite_value(material->normal_scale) &&
        material->metallic >= 0.0f && material->metallic <= 1.0f &&
        material->roughness >= 0.0f && material->roughness <= 1.0f &&
        material->normal_scale >= 0.0f;
}

void hyr_render_device_init(HyrRenderDevice *device) {
    if (device == NULL) return;
    memset(device, 0, sizeof(*device));
    device->state = HYR_RENDER_DEVICE_CLOSED;
}

HyrRenderDeviceStatus hyr_render_frame_validate(const HyrRenderFrameV1 *frame) {
    uint32_t index;
    uint32_t other;
    if (frame == NULL || frame->frame_id == 0u ||
        !matrix_valid(frame->view_projection) ||
        !finite_value(frame->camera_position[0]) ||
        !finite_value(frame->camera_position[1]) ||
        !finite_value(frame->camera_position[2]) ||
        !finite_value(frame->exposure) || frame->exposure < 0.0f ||
        frame->vertex_count > HYR_RENDER_MAX_VERTICES ||
        frame->index_count > HYR_RENDER_MAX_INDICES ||
        frame->draw_count > HYR_RENDER_MAX_DRAWS ||
        frame->material_count > HYR_RENDER_MAX_MATERIALS ||
        (frame->vertices == NULL && frame->vertex_count != 0u) ||
        (frame->indices == NULL && frame->index_count != 0u) ||
        (frame->materials == NULL && frame->material_count != 0u) ||
        (frame->draws == NULL && frame->draw_count != 0u) ||
        (frame->index_count % 3u) != 0u) return HYR_RENDER_DEVICE_INVALID;
    for (index = 0u; index < 4u; ++index) {
        if (!finite_value(frame->clear_color_rgba[index]) ||
            frame->clear_color_rgba[index] < 0.0f ||
            frame->clear_color_rgba[index] > 1.0f) return HYR_RENDER_DEVICE_INVALID;
    }
    for (index = 0u; index < frame->vertex_count; ++index) {
        const HyrRenderVertex *vertex = &frame->vertices[index];
        uint32_t component;
        for (component = 0u; component < 3u; ++component) {
            if (!finite_value(vertex->position[component]) ||
                !finite_value(vertex->normal[component])) return HYR_RENDER_DEVICE_INVALID;
        }
        for (component = 0u; component < 2u; ++component) {
            if (!finite_value(vertex->uv[component])) return HYR_RENDER_DEVICE_INVALID;
        }
        for (component = 0u; component < 4u; ++component) {
            if (!finite_value(vertex->color_rgba[component]) ||
                vertex->color_rgba[component] < 0.0f ||
                vertex->color_rgba[component] > 1.0f) return HYR_RENDER_DEVICE_INVALID;
        }
    }
    for (index = 0u; index < frame->index_count; ++index) {
        if (frame->indices[index] >= frame->vertex_count) return HYR_RENDER_DEVICE_INVALID;
    }
    for (index = 0u; index < frame->material_count; ++index) {
        if (!material_valid(&frame->materials[index])) return HYR_RENDER_DEVICE_INVALID;
    }
    for (index = 0u; index < frame->draw_count; ++index) {
        const HyrRenderDraw *draw = &frame->draws[index];
        uint32_t element;
        if (draw->object_id == 0u || draw->index_count == 0u ||
            (draw->index_count % 3u) != 0u ||
            draw->first_index > frame->index_count ||
            draw->index_count > frame->index_count - draw->first_index ||
            draw->material_index >= frame->material_count ||
            !matrix_valid(draw->model_matrix)) return HYR_RENDER_DEVICE_INVALID;
        for (other = index + 1u; other < frame->draw_count; ++other) {
            if (frame->draws[other].object_id == draw->object_id) {
                return HYR_RENDER_DEVICE_INVALID;
            }
        }
        for (element = draw->first_index;
             element < draw->first_index + draw->index_count; ++element) {
            if (frame->indices[element] >= frame->vertex_count) {
                return HYR_RENDER_DEVICE_INVALID;
            }
        }
    }
    return HYR_RENDER_DEVICE_OK;
}

static int config_valid(const HyrRenderDeviceConfig *config) {
    return config != NULL && config->width > 0u && config->height > 0u &&
        config->width <= HYR_RENDER_MAX_WIDTH &&
        config->height <= HYR_RENDER_MAX_HEIGHT &&
        config->frames_in_flight > 0u && config->frames_in_flight <= 3u;
}

static int provider_valid(const HyrRenderDeviceProviderV1 *provider) {
    return provider != NULL &&
        provider->abi_version == HYR_RENDER_PROVIDER_ABI &&
        provider->struct_size >= sizeof(HyrRenderDeviceProviderV1) &&
        (provider->backend == HYR_RENDER_BACKEND_VULKAN ||
         provider->backend == HYR_RENDER_BACKEND_WEBGPU) &&
        provider->provider_name != NULL && provider->provider_name[0] != '\0' &&
        provider->create != NULL && provider->destroy != NULL &&
        provider->resize != NULL && provider->begin_frame != NULL &&
        provider->submit != NULL && provider->abort_frame != NULL &&
        provider->present != NULL;
}

HyrRenderDeviceStatus hyr_render_device_open(
    HyrRenderDevice *device,
    const HyrRenderDeviceProviderV1 *provider,
    void *provider_context,
    const HyrRenderDeviceConfig *config) {
    void *native_device = NULL;
    HyrRenderDeviceStatus status;
    if (device == NULL || !provider_valid(provider) || !config_valid(config)) {
        return HYR_RENDER_DEVICE_INVALID;
    }
    if ((provider->capabilities & config->required_capabilities) !=
        config->required_capabilities) return HYR_RENDER_DEVICE_UNSUPPORTED;
    if (device->state == HYR_RENDER_DEVICE_OPEN ||
        device->state == HYR_RENDER_DEVICE_LOST_STATE) return HYR_RENDER_DEVICE_INVALID;
    status = provider->create(provider_context, config, &native_device);
    if (status != HYR_RENDER_DEVICE_OK) return status;
    if (native_device == NULL) return HYR_RENDER_DEVICE_BACKEND_ERROR;
    memset(device, 0, sizeof(*device));
    device->provider = provider;
    device->native_device = native_device;
    device->config = *config;
    device->surface_generation = 1u;
    device->state = HYR_RENDER_DEVICE_OPEN;
    return HYR_RENDER_DEVICE_OK;
}

void hyr_render_device_close(HyrRenderDevice *device) {
    if (device == NULL) return;
    if (device->native_device != NULL && device->provider != NULL &&
        device->provider->destroy != NULL) {
        device->provider->destroy(device->native_device);
    }
    memset(device, 0, sizeof(*device));
    device->state = HYR_RENDER_DEVICE_CLOSED;
}

HyrRenderDeviceStatus hyr_render_device_resize(
    HyrRenderDevice *device, uint32_t width, uint32_t height) {
    HyrRenderDeviceStatus status;
    if (device == NULL || device->state != HYR_RENDER_DEVICE_OPEN ||
        device->provider == NULL || device->native_device == NULL ||
        width == 0u || height == 0u ||
        width > HYR_RENDER_MAX_WIDTH || height > HYR_RENDER_MAX_HEIGHT) {
        return HYR_RENDER_DEVICE_INVALID;
    }
    status = device->provider->resize(device->native_device, width, height);
    if (status == HYR_RENDER_DEVICE_LOST) {
        device->state = HYR_RENDER_DEVICE_LOST_STATE;
        return status;
    }
    if (status != HYR_RENDER_DEVICE_OK) return status;
    device->config.width = width;
    device->config.height = height;
    ++device->surface_generation;
    if (device->surface_generation == 0u) device->surface_generation = 1u;
    return HYR_RENDER_DEVICE_OK;
}

HyrRenderDeviceStatus hyr_render_device_render(
    HyrRenderDevice *device, const HyrRenderFrameV1 *frame) {
    HyrRenderDeviceStatus status;
    if (device == NULL || device->state != HYR_RENDER_DEVICE_OPEN ||
        device->provider == NULL || device->native_device == NULL) {
        return HYR_RENDER_DEVICE_INVALID;
    }
    status = hyr_render_frame_validate(frame);
    if (status != HYR_RENDER_DEVICE_OK) return status;
    status = device->provider->begin_frame(device->native_device, frame->frame_id);
    if (status == HYR_RENDER_DEVICE_LOST) {
        device->state = HYR_RENDER_DEVICE_LOST_STATE;
        return status;
    }
    if (status != HYR_RENDER_DEVICE_OK) return status;
    status = device->provider->submit(device->native_device, frame);
    if (status != HYR_RENDER_DEVICE_OK) {
        device->provider->abort_frame(device->native_device);
        if (status == HYR_RENDER_DEVICE_LOST) device->state = HYR_RENDER_DEVICE_LOST_STATE;
        return status;
    }
    status = device->provider->present(device->native_device);
    if (status == HYR_RENDER_DEVICE_LOST) {
        device->state = HYR_RENDER_DEVICE_LOST_STATE;
        return status;
    }
    if (status == HYR_RENDER_DEVICE_OK) ++device->submitted_frames;
    return status;
}
