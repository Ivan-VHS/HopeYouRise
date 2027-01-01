#include "hyr/hyr_scene3d.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void set_transform(HyrScene3DTransform *transform) {
    transform->rotation_xyzw[3] = 1.0f;
    transform->scale[0] = 1.0f;
    transform->scale[1] = 1.0f;
    transform->scale[2] = 1.0f;
}

static void make_document(HyrScene3DDocument *document) {
    HyrScene3DEntity *root;
    HyrScene3DEntity *child;
    hyr_scene3d_init(document, UINT64_C(0x123456789), 60u);

    document->material_count = 1u;
    document->materials[0].base_color_rgba[0] = 0.8f;
    document->materials[0].base_color_rgba[1] = 0.7f;
    document->materials[0].base_color_rgba[2] = 0.6f;
    document->materials[0].base_color_rgba[3] = 1.0f;
    document->materials[0].roughness = 0.45f;
    document->materials[0].normal_scale = 1.0f;

    document->entity_count = 2u;
    root = &document->entities[0];
    root->id = 100u;
    root->generation = 1u;
    root->component_mask = HYR_SCENE3D_COMPONENT_MESH |
        HYR_SCENE3D_COMPONENT_CAMERA;
    set_transform(&root->transform);
    root->mesh.mesh_asset = 501u;
    root->mesh.material_index = 0u;
    root->camera.vertical_fov_radians = 1.0471976f;
    root->camera.near_plane = 0.1f;
    root->camera.far_plane = 1000.0f;
    root->camera.exposure = 1.0f;

    child = &document->entities[1];
    child->id = 101u;
    child->parent_id = root->id;
    child->generation = 2u;
    child->component_mask = HYR_SCENE3D_COMPONENT_RIGID_BODY |
        HYR_SCENE3D_COMPONENT_LIGHT;
    set_transform(&child->transform);
    child->rigid_body.shape = HYR_SCENE3D_SHAPE_BOX;
    child->rigid_body.motion = HYR_SCENE3D_MOTION_DYNAMIC;
    child->rigid_body.half_extents[0] = 0.5f;
    child->rigid_body.half_extents[1] = 0.5f;
    child->rigid_body.half_extents[2] = 0.5f;
    child->rigid_body.mass = 2.0f;
    child->rigid_body.friction = 0.6f;
    child->rigid_body.restitution = 0.1f;
    child->light.type = HYR_SCENE3D_LIGHT_POINT;
    child->light.color_rgb[0] = 1.0f;
    child->light.color_rgb[1] = 0.8f;
    child->light.color_rgb[2] = 0.6f;
    child->light.intensity = 1200.0f;
    child->light.range = 12.0f;
}

int main(void) {
    HyrScene3DDocument source;
    HyrScene3DDocument restored;
    uint8_t encoded[HYR_SCENE3D_MAX_BYTES];
    size_t required = 0u;

    make_document(&source);
    assert(hyr_scene3d_validate(&source) == HYR_SCENE3D_OK);
    assert(hyr_scene3d_encoded_size(&source, &required) == HYR_SCENE3D_OK);
    assert(required < sizeof(encoded));
    assert(hyr_scene3d_encode(&source, NULL, 0u, &required) ==
        HYR_SCENE3D_BUFFER_SMALL);
    assert(hyr_scene3d_encode(&source, encoded, sizeof(encoded), &required) ==
        HYR_SCENE3D_OK);

    memset(&restored, 0, sizeof(restored));
    assert(hyr_scene3d_decode(&restored, encoded, required) == HYR_SCENE3D_OK);
    assert(restored.scene_id == source.scene_id);
    assert(restored.tick_hz == 60u);
    assert(restored.entity_count == 2u);
    assert(restored.material_count == 1u);
    assert(restored.entities[1].parent_id == 100u);
    assert(restored.entities[1].rigid_body.mass == 2.0f);
    assert(restored.materials[0].roughness == 0.45f);

    encoded[required - 5u] ^= 0x40u;
    restored.scene_id = 77u;
    assert(hyr_scene3d_decode(&restored, encoded, required) ==
        HYR_SCENE3D_CORRUPT);
    assert(restored.scene_id == 77u);

    make_document(&source);
    source.entities[0].parent_id = source.entities[1].id;
    assert(hyr_scene3d_validate(&source) == HYR_SCENE3D_INVALID);

    make_document(&source);
    source.entities[0].mesh.material_index = 2u;
    assert(hyr_scene3d_validate(&source) == HYR_SCENE3D_INVALID);

    make_document(&source);
    source.materials[0].metallic = 1.5f;
    assert(hyr_scene3d_validate(&source) == HYR_SCENE3D_INVALID);

    /* Inactive component storage is not part of the document and is
     * canonicalized to zero, even when a caller has not initialized it. */
    make_document(&source);
    memset(&source.entities[0].light, 0xFF, sizeof(source.entities[0].light));
    assert(hyr_scene3d_encode(&source, encoded, sizeof(encoded), &required) ==
        HYR_SCENE3D_OK);
    assert(hyr_scene3d_decode(&restored, encoded, required) == HYR_SCENE3D_OK);
    assert(restored.entities[0].light.intensity == 0.0f);
    assert(restored.entities[0].light.color_rgb[0] == 0.0f);

    /* Output buffers may not alias the source document or size result. */
    assert(hyr_scene3d_encode(&source, (uint8_t *)&source,
        sizeof(source), &required) == HYR_SCENE3D_INVALID);

    return 0;
}
