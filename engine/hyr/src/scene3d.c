#include "hyr/hyr_scene3d.h"

#include <float.h>
#include <math.h>
#include <string.h>

_Static_assert(sizeof(float) == 4u && FLT_RADIX == 2 && FLT_MANT_DIG == 24,
    "HYR scene archives require IEEE-754 binary32 floats");

#define HYR_SCENE3D_COMPONENT_MASK (HYR_SCENE3D_COMPONENT_MESH | \
    HYR_SCENE3D_COMPONENT_CAMERA | HYR_SCENE3D_COMPONENT_LIGHT | \
    HYR_SCENE3D_COMPONENT_RIGID_BODY)

static int finite_float(float value) {
    return isfinite(value) != 0;
}

static void put_u32(uint8_t **cursor, uint32_t value) {
    (*cursor)[0] = (uint8_t)value;
    (*cursor)[1] = (uint8_t)(value >> 8);
    (*cursor)[2] = (uint8_t)(value >> 16);
    (*cursor)[3] = (uint8_t)(value >> 24);
    *cursor += 4;
}

static void put_u64(uint8_t **cursor, uint64_t value) {
    put_u32(cursor, (uint32_t)value);
    put_u32(cursor, (uint32_t)(value >> 32));
}

static void put_f32(uint8_t **cursor, float value) {
    uint32_t bits = 0u;
    memcpy(&bits, &value, sizeof(bits));
    put_u32(cursor, bits);
}

static uint32_t get_u32(const uint8_t **cursor) {
    uint32_t value = (uint32_t)(*cursor)[0] |
        ((uint32_t)(*cursor)[1] << 8) |
        ((uint32_t)(*cursor)[2] << 16) |
        ((uint32_t)(*cursor)[3] << 24);
    *cursor += 4;
    return value;
}

static uint64_t get_u64(const uint8_t **cursor) {
    uint64_t low = get_u32(cursor);
    uint64_t high = get_u32(cursor);
    return low | (high << 32);
}

static float get_f32(const uint8_t **cursor) {
    uint32_t bits = get_u32(cursor);
    float value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int ranges_overlap(
    const void *left, size_t left_size,
    const void *right, size_t right_size) {
    uintptr_t left_begin = (uintptr_t)left;
    uintptr_t right_begin = (uintptr_t)right;
    if (left_size > UINTPTR_MAX - left_begin ||
        right_size > UINTPTR_MAX - right_begin) return 1;
    return left_begin < right_begin + right_size &&
        right_begin < left_begin + left_size;
}

static void put_zero_floats(uint8_t **cursor, size_t count) {
    while (count > 0u) {
        put_u32(cursor, 0u);
        --count;
    }
}

static uint32_t crc32_bytes(const uint8_t *bytes, size_t length) {
    uint32_t crc = UINT32_C(0xffffffff);
    size_t index;
    for (index = 0u; index < length; ++index) {
        uint32_t bit;
        crc ^= bytes[index];
        for (bit = 0u; bit < 8u; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (UINT32_C(0xedb88320) & mask);
        }
    }
    return ~crc;
}

static int material_valid(const HyrScene3DMaterial *material) {
    size_t index;
    for (index = 0u; index < 4u; ++index) {
        if (!finite_float(material->base_color_rgba[index]) ||
            material->base_color_rgba[index] < 0.0f ||
            material->base_color_rgba[index] > 1.0f) return 0;
    }
    for (index = 0u; index < 3u; ++index) {
        if (!finite_float(material->emissive_rgb[index]) ||
            material->emissive_rgb[index] < 0.0f) return 0;
    }
    return finite_float(material->metallic) &&
        finite_float(material->roughness) &&
        finite_float(material->normal_scale) &&
        material->metallic >= 0.0f && material->metallic <= 1.0f &&
        material->roughness >= 0.0f && material->roughness <= 1.0f &&
        material->normal_scale >= 0.0f;
}

static int transform_valid(const HyrScene3DTransform *transform) {
    float quaternion_length = 0.0f;
    size_t index;
    for (index = 0u; index < 3u; ++index) {
        if (!finite_float(transform->position[index]) ||
            !finite_float(transform->scale[index]) ||
            fabsf(transform->scale[index]) < 1.0e-6f) return 0;
    }
    for (index = 0u; index < 4u; ++index) {
        if (!finite_float(transform->rotation_xyzw[index])) return 0;
        quaternion_length += transform->rotation_xyzw[index] *
            transform->rotation_xyzw[index];
    }
    return finite_float(quaternion_length) && quaternion_length > 1.0e-8f;
}

static int entity_index_by_id(const HyrScene3DDocument *document, uint64_t id) {
    uint32_t index;
    for (index = 0u; index < document->entity_count; ++index) {
        if (document->entities[index].id == id) return (int)index;
    }
    return -1;
}

static int entity_hierarchy_valid(const HyrScene3DDocument *document, uint32_t start) {
    uint64_t parent = document->entities[start].parent_id;
    uint32_t depth;
    for (depth = 0u; parent != 0u; ++depth) {
        int parent_index;
        if (depth >= document->entity_count) return 0;
        parent_index = entity_index_by_id(document, parent);
        if (parent_index < 0 || (uint32_t)parent_index == start) return 0;
        parent = document->entities[(uint32_t)parent_index].parent_id;
    }
    return 1;
}

static int camera_valid(const HyrScene3DCameraComponent *camera) {
    return finite_float(camera->vertical_fov_radians) &&
        finite_float(camera->near_plane) && finite_float(camera->far_plane) &&
        finite_float(camera->exposure) &&
        camera->vertical_fov_radians > 0.05f &&
        camera->vertical_fov_radians < 3.13f &&
        camera->near_plane > 0.0f &&
        camera->far_plane > camera->near_plane &&
        camera->exposure >= 0.0f;
}

static int light_valid(const HyrScene3DLightComponent *light) {
    size_t index;
    if (light->type < HYR_SCENE3D_LIGHT_DIRECTIONAL ||
        light->type > HYR_SCENE3D_LIGHT_SPOT ||
        !finite_float(light->intensity) || light->intensity < 0.0f ||
        !finite_float(light->range) ||
        !finite_float(light->inner_cone_radians) ||
        !finite_float(light->outer_cone_radians)) return 0;
    for (index = 0u; index < 3u; ++index) {
        if (!finite_float(light->color_rgb[index]) ||
            light->color_rgb[index] < 0.0f) return 0;
    }
    if (light->type == HYR_SCENE3D_LIGHT_DIRECTIONAL) return 1;
    if (light->range <= 0.0f) return 0;
    if (light->type == HYR_SCENE3D_LIGHT_SPOT) {
        return light->inner_cone_radians >= 0.0f &&
            light->outer_cone_radians > light->inner_cone_radians &&
            light->outer_cone_radians < 3.1415926f;
    }
    return 1;
}

static int rigid_body_valid(const HyrScene3DRigidBodyComponent *body) {
    size_t index;
    if (body->shape < HYR_SCENE3D_SHAPE_BOX ||
        body->shape > HYR_SCENE3D_SHAPE_CAPSULE ||
        body->motion < HYR_SCENE3D_MOTION_STATIC ||
        body->motion > HYR_SCENE3D_MOTION_DYNAMIC ||
        !finite_float(body->radius) || !finite_float(body->half_height) ||
        !finite_float(body->mass) || !finite_float(body->friction) ||
        !finite_float(body->restitution) ||
        !finite_float(body->linear_damping) ||
        !finite_float(body->angular_damping) ||
        body->radius < 0.0f || body->half_height < 0.0f ||
        body->friction < 0.0f || body->friction > 1.0f ||
        body->restitution < 0.0f || body->restitution > 1.0f ||
        body->linear_damping < 0.0f || body->angular_damping < 0.0f) return 0;
    if (body->motion == HYR_SCENE3D_MOTION_DYNAMIC && body->mass <= 0.0f) return 0;
    if (body->shape == HYR_SCENE3D_SHAPE_BOX) {
        for (index = 0u; index < 3u; ++index) {
            if (!finite_float(body->half_extents[index]) ||
                body->half_extents[index] <= 0.0f) return 0;
        }
    } else if (body->radius <= 0.0f) {
        return 0;
    }
    return 1;
}

void hyr_scene3d_init(HyrScene3DDocument *document, uint64_t scene_id, uint32_t tick_hz) {
    if (document == NULL) return;
    memset(document, 0, sizeof(*document));
    document->scene_id = scene_id;
    document->tick_hz = tick_hz;
}

HyrScene3DStatus hyr_scene3d_validate(const HyrScene3DDocument *document) {
    uint32_t index;
    uint32_t other;
    if (document == NULL || document->scene_id == 0u ||
        document->tick_hz == 0u || document->tick_hz > 1000u ||
        document->entity_count > HYR_SCENE3D_MAX_ENTITIES ||
        document->material_count > HYR_SCENE3D_MAX_MATERIALS) return HYR_SCENE3D_INVALID;
    for (index = 0u; index < document->material_count; ++index) {
        if (!material_valid(&document->materials[index])) return HYR_SCENE3D_INVALID;
    }
    for (index = 0u; index < document->entity_count; ++index) {
        const HyrScene3DEntity *entity = &document->entities[index];
        if (entity->id == 0u || entity->generation == 0u ||
            (entity->component_mask & ~HYR_SCENE3D_COMPONENT_MASK) != 0u ||
            !transform_valid(&entity->transform)) return HYR_SCENE3D_INVALID;
        for (other = index + 1u; other < document->entity_count; ++other) {
            if (document->entities[other].id == entity->id) return HYR_SCENE3D_INVALID;
        }
        if (!entity_hierarchy_valid(document, index)) return HYR_SCENE3D_INVALID;
        if ((entity->component_mask & HYR_SCENE3D_COMPONENT_MESH) != 0u &&
            (entity->mesh.mesh_asset == 0u ||
             entity->mesh.material_index >= document->material_count)) return HYR_SCENE3D_INVALID;
        if ((entity->component_mask & HYR_SCENE3D_COMPONENT_CAMERA) != 0u &&
            !camera_valid(&entity->camera)) return HYR_SCENE3D_INVALID;
        if ((entity->component_mask & HYR_SCENE3D_COMPONENT_LIGHT) != 0u &&
            !light_valid(&entity->light)) return HYR_SCENE3D_INVALID;
        if ((entity->component_mask & HYR_SCENE3D_COMPONENT_RIGID_BODY) != 0u &&
            !rigid_body_valid(&entity->rigid_body)) return HYR_SCENE3D_INVALID;
    }
    return HYR_SCENE3D_OK;
}

HyrScene3DStatus hyr_scene3d_encoded_size(
    const HyrScene3DDocument *document, size_t *required_bytes) {
    size_t required;
    if (required_bytes == NULL ||
        hyr_scene3d_validate(document) != HYR_SCENE3D_OK) return HYR_SCENE3D_INVALID;
    required = HYR_SCENE3D_HEADER_BYTES +
        (size_t)document->material_count * HYR_SCENE3D_MATERIAL_BYTES +
        (size_t)document->entity_count * HYR_SCENE3D_ENTITY_BYTES +
        HYR_SCENE3D_TRAILER_BYTES;
    *required_bytes = required;
    return HYR_SCENE3D_OK;
}

static void encode_material(uint8_t **cursor, const HyrScene3DMaterial *material) {
    size_t index;
    for (index = 0u; index < 4u; ++index) put_f32(cursor, material->base_color_rgba[index]);
    for (index = 0u; index < 3u; ++index) put_f32(cursor, material->emissive_rgb[index]);
    put_f32(cursor, material->metallic);
    put_f32(cursor, material->roughness);
    put_f32(cursor, material->normal_scale);
    put_u64(cursor, material->base_color_texture);
    put_u64(cursor, material->normal_texture);
    put_u64(cursor, material->metallic_roughness_texture);
    put_u64(cursor, material->emissive_texture);
    put_u32(cursor, material->flags);
}

static void encode_entity(uint8_t **cursor, const HyrScene3DEntity *entity) {
    size_t index;
    put_u64(cursor, entity->id);
    put_u64(cursor, entity->parent_id);
    put_u32(cursor, entity->generation);
    put_u32(cursor, entity->flags);
    put_u32(cursor, entity->component_mask);
    for (index = 0u; index < 3u; ++index) put_f32(cursor, entity->transform.position[index]);
    for (index = 0u; index < 4u; ++index) put_f32(cursor, entity->transform.rotation_xyzw[index]);
    for (index = 0u; index < 3u; ++index) put_f32(cursor, entity->transform.scale[index]);
    if ((entity->component_mask & HYR_SCENE3D_COMPONENT_MESH) != 0u) {
        put_u64(cursor, entity->mesh.mesh_asset);
        put_u32(cursor, entity->mesh.material_index);
        put_u32(cursor, entity->mesh.flags);
    } else {
        put_u64(cursor, 0u);
        put_u32(cursor, 0u);
        put_u32(cursor, 0u);
    }
    if ((entity->component_mask & HYR_SCENE3D_COMPONENT_CAMERA) != 0u) {
        put_f32(cursor, entity->camera.vertical_fov_radians);
        put_f32(cursor, entity->camera.near_plane);
        put_f32(cursor, entity->camera.far_plane);
        put_f32(cursor, entity->camera.exposure);
        put_u32(cursor, entity->camera.flags);
    } else {
        put_zero_floats(cursor, 4u);
        put_u32(cursor, 0u);
    }
    if ((entity->component_mask & HYR_SCENE3D_COMPONENT_LIGHT) != 0u) {
        put_u32(cursor, (uint32_t)entity->light.type);
        for (index = 0u; index < 3u; ++index) put_f32(cursor, entity->light.color_rgb[index]);
        put_f32(cursor, entity->light.intensity);
        put_f32(cursor, entity->light.range);
        put_f32(cursor, entity->light.inner_cone_radians);
        put_f32(cursor, entity->light.outer_cone_radians);
    } else {
        put_u32(cursor, 0u);
        put_zero_floats(cursor, 7u);
    }
    if ((entity->component_mask & HYR_SCENE3D_COMPONENT_RIGID_BODY) != 0u) {
        put_u32(cursor, (uint32_t)entity->rigid_body.shape);
        put_u32(cursor, (uint32_t)entity->rigid_body.motion);
        for (index = 0u; index < 3u; ++index) put_f32(cursor, entity->rigid_body.half_extents[index]);
        put_f32(cursor, entity->rigid_body.radius);
        put_f32(cursor, entity->rigid_body.half_height);
        put_f32(cursor, entity->rigid_body.mass);
        put_f32(cursor, entity->rigid_body.friction);
        put_f32(cursor, entity->rigid_body.restitution);
        put_f32(cursor, entity->rigid_body.linear_damping);
        put_f32(cursor, entity->rigid_body.angular_damping);
        put_u32(cursor, entity->rigid_body.flags);
    } else {
        put_u32(cursor, 0u);
        put_u32(cursor, 0u);
        put_zero_floats(cursor, 10u);
        put_u32(cursor, 0u);
    }
}

HyrScene3DStatus hyr_scene3d_encode(
    const HyrScene3DDocument *document,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes) {
    size_t required;
    uint8_t *cursor;
    uint32_t index;
    if (document == NULL || required_bytes == NULL ||
        ranges_overlap(document, sizeof(*document),
            required_bytes, sizeof(*required_bytes))) return HYR_SCENE3D_INVALID;
    if (hyr_scene3d_encoded_size(document, &required) != HYR_SCENE3D_OK) return HYR_SCENE3D_INVALID;
    if (output != NULL && output_capacity >= required &&
        (ranges_overlap(document, sizeof(*document), output, required) ||
         ranges_overlap(output, required, required_bytes, sizeof(*required_bytes)))) {
        return HYR_SCENE3D_INVALID;
    }
    *required_bytes = required;
    if (output == NULL || output_capacity < required) return HYR_SCENE3D_BUFFER_SMALL;
    cursor = output;
    memcpy(cursor, "HYR3DS1\0", 8u);
    cursor += 8u;
    put_u32(&cursor, HYR_SCENE3D_VERSION);
    put_u32(&cursor, document->tick_hz);
    put_u64(&cursor, document->scene_id);
    put_u32(&cursor, document->entity_count);
    put_u32(&cursor, document->material_count);
    for (index = 0u; index < document->material_count; ++index) {
        encode_material(&cursor, &document->materials[index]);
    }
    for (index = 0u; index < document->entity_count; ++index) {
        encode_entity(&cursor, &document->entities[index]);
    }
    put_u32(&cursor, crc32_bytes(output, required - HYR_SCENE3D_TRAILER_BYTES));
    return HYR_SCENE3D_OK;
}

static void decode_material(const uint8_t **cursor, HyrScene3DMaterial *material) {
    size_t index;
    for (index = 0u; index < 4u; ++index) material->base_color_rgba[index] = get_f32(cursor);
    for (index = 0u; index < 3u; ++index) material->emissive_rgb[index] = get_f32(cursor);
    material->metallic = get_f32(cursor);
    material->roughness = get_f32(cursor);
    material->normal_scale = get_f32(cursor);
    material->base_color_texture = get_u64(cursor);
    material->normal_texture = get_u64(cursor);
    material->metallic_roughness_texture = get_u64(cursor);
    material->emissive_texture = get_u64(cursor);
    material->flags = get_u32(cursor);
}

static void decode_entity(const uint8_t **cursor, HyrScene3DEntity *entity) {
    size_t index;
    entity->id = get_u64(cursor);
    entity->parent_id = get_u64(cursor);
    entity->generation = get_u32(cursor);
    entity->flags = get_u32(cursor);
    entity->component_mask = get_u32(cursor);
    for (index = 0u; index < 3u; ++index) entity->transform.position[index] = get_f32(cursor);
    for (index = 0u; index < 4u; ++index) entity->transform.rotation_xyzw[index] = get_f32(cursor);
    for (index = 0u; index < 3u; ++index) entity->transform.scale[index] = get_f32(cursor);
    entity->mesh.mesh_asset = get_u64(cursor);
    entity->mesh.material_index = get_u32(cursor);
    entity->mesh.flags = get_u32(cursor);
    entity->camera.vertical_fov_radians = get_f32(cursor);
    entity->camera.near_plane = get_f32(cursor);
    entity->camera.far_plane = get_f32(cursor);
    entity->camera.exposure = get_f32(cursor);
    entity->camera.flags = get_u32(cursor);
    entity->light.type = (HyrScene3DLightType)get_u32(cursor);
    for (index = 0u; index < 3u; ++index) entity->light.color_rgb[index] = get_f32(cursor);
    entity->light.intensity = get_f32(cursor);
    entity->light.range = get_f32(cursor);
    entity->light.inner_cone_radians = get_f32(cursor);
    entity->light.outer_cone_radians = get_f32(cursor);
    entity->rigid_body.shape = (HyrScene3DShape)get_u32(cursor);
    entity->rigid_body.motion = (HyrScene3DMotion)get_u32(cursor);
    for (index = 0u; index < 3u; ++index) entity->rigid_body.half_extents[index] = get_f32(cursor);
    entity->rigid_body.radius = get_f32(cursor);
    entity->rigid_body.half_height = get_f32(cursor);
    entity->rigid_body.mass = get_f32(cursor);
    entity->rigid_body.friction = get_f32(cursor);
    entity->rigid_body.restitution = get_f32(cursor);
    entity->rigid_body.linear_damping = get_f32(cursor);
    entity->rigid_body.angular_damping = get_f32(cursor);
    entity->rigid_body.flags = get_u32(cursor);
}

HyrScene3DStatus hyr_scene3d_decode(
    HyrScene3DDocument *document,
    const uint8_t *encoded,
    size_t encoded_bytes) {
    HyrScene3DDocument staged;
    const uint8_t *cursor;
    uint32_t version;
    uint32_t index;
    uint32_t expected_crc;
    size_t expected_bytes;
    if (document == NULL || encoded == NULL ||
        encoded_bytes < HYR_SCENE3D_HEADER_BYTES + HYR_SCENE3D_TRAILER_BYTES ||
        encoded_bytes > HYR_SCENE3D_MAX_BYTES) return HYR_SCENE3D_INVALID;
    if (memcmp(encoded, "HYR3DS1\0", 8u) != 0) return HYR_SCENE3D_CORRUPT;
    cursor = encoded + 8u;
    version = get_u32(&cursor);
    if (version != HYR_SCENE3D_VERSION) return HYR_SCENE3D_UNSUPPORTED_VERSION;
    /* Header fields are decoded explicitly to keep the on-disk layout fixed. */
    cursor = encoded + 12u;
    staged.tick_hz = get_u32(&cursor);
    staged.scene_id = get_u64(&cursor);
    staged.entity_count = get_u32(&cursor);
    staged.material_count = get_u32(&cursor);
    if (staged.entity_count > HYR_SCENE3D_MAX_ENTITIES ||
        staged.material_count > HYR_SCENE3D_MAX_MATERIALS) return HYR_SCENE3D_CAPACITY;
    expected_bytes = HYR_SCENE3D_HEADER_BYTES +
        (size_t)staged.material_count * HYR_SCENE3D_MATERIAL_BYTES +
        (size_t)staged.entity_count * HYR_SCENE3D_ENTITY_BYTES +
        HYR_SCENE3D_TRAILER_BYTES;
    if (encoded_bytes != expected_bytes) return HYR_SCENE3D_CORRUPT;
    expected_crc = (uint32_t)encoded[encoded_bytes - 4u] |
        ((uint32_t)encoded[encoded_bytes - 3u] << 8) |
        ((uint32_t)encoded[encoded_bytes - 2u] << 16) |
        ((uint32_t)encoded[encoded_bytes - 1u] << 24);
    if (crc32_bytes(encoded, encoded_bytes - 4u) != expected_crc) return HYR_SCENE3D_CORRUPT;
    cursor = encoded + HYR_SCENE3D_HEADER_BYTES;
    for (index = 0u; index < staged.material_count; ++index) {
        decode_material(&cursor, &staged.materials[index]);
    }
    for (index = 0u; index < staged.entity_count; ++index) {
        decode_entity(&cursor, &staged.entities[index]);
    }
    if (hyr_scene3d_validate(&staged) != HYR_SCENE3D_OK) return HYR_SCENE3D_CORRUPT;
    *document = staged;
    return HYR_SCENE3D_OK;
}
