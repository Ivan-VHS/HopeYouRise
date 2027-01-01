#include "hyr/hyr_editor_bridge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    HyrEditorSession *session = NULL;
    HyrHandle entity;
    HyrEditorSessionInfo info;
    HyrEditorEntityInfo listed[4];
    HyrEditorEntityInfo snapshot;
    HyrReport report;
    HyrPhysicsReport physics;
    HyrEditorScene3DInfo scene3d_info;
    uint32_t can_undo3d = 0u;
    uint32_t can_redo3d = 0u;
    HyrScene3DEntity scene3d_entities[4];
    HyrScene3DMaterial scene3d_materials[2];
    HyrScene3DMaterial material3d = {0};
    HyrScene3DTransform transform3d = {{0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}};
    HyrScene3DMeshComponent mesh3d = {501u, 0u, 0u};
    HyrScene3DCameraComponent camera3d = {1.0471976f, 0.1f, 500.0f, 1.0f, 0u};
    HyrScene3DLightComponent light3d = {
        HYR_SCENE3D_LIGHT_POINT, {1.0f, 0.9f, 0.8f}, 1200.0f, 12.0f, 0.0f, 0.0f
    };
    HyrScene3DRigidBodyComponent rigid3d = {
        HYR_SCENE3D_SHAPE_BOX, HYR_SCENE3D_MOTION_DYNAMIC,
        {0.5f, 0.5f, 0.5f}, 0.0f, 0.0f, 2.0f, 0.6f, 0.1f, 0.02f, 0.04f, 0u
    };
    uint8_t scene3d_bytes[HYR_SCENE3D_MAX_BYTES];
    uint64_t root3d = 0u;
    uint64_t child3d = 0u;
    uint32_t material3d_index = 0u;
    size_t scene3d_required = 0u;
    uint32_t pixels[128u * 96u];
    uint8_t scene[HYR_SCENE_SAVE_BYTES];
    size_t required = 0u;
    uint64_t before_hash = 0u;
    uint64_t after_hash = 0u;

    assert(hyr_editor_bridge_abi_version() == HYR_EDITOR_BRIDGE_ABI_VERSION);
    assert(hyr_editor_session_create(9001u, 60u, &session) == HYR_OK);
    assert(session != NULL);
    assert(hyr_editor_session_info(session, &info) == HYR_OK);
    assert(info.world_id == 9001u && info.tick_hz == 60u && info.entity_count == 0u);

    assert(hyr_editor_entity_create(
        session, 10 * HYR_Q16_ONE, 12 * HYR_Q16_ONE,
        32, 24, 0, UINT32_C(0xffffd400), &entity) == HYR_OK);
    assert(hyr_editor_entity_list(session, NULL, 0u, &required) == HYR_BUFFER_SMALL);
    assert(required == 1u);
    assert(hyr_editor_entity_list(session, listed, 4u, &required) == HYR_OK);
    assert(required == 1u && listed[0].index == entity.index);
    assert(listed[0].generation == entity.generation);
    assert(listed[0].sprite.color == UINT32_C(0xffffd400));

    assert(hyr_editor_entity_select(session, entity) == HYR_OK);
    assert(hyr_editor_entity_transform(
        session,
        (HyrTransform){20 * HYR_Q16_ONE, 14 * HYR_Q16_ONE,
                       HYR_Q16_ONE, HYR_Q16_ONE}) == HYR_OK);
    assert(hyr_editor_entity_snapshot(session, entity, &snapshot) == HYR_OK);
    assert(snapshot.transform.x == 20 * HYR_Q16_ONE);
    assert(hyr_editor_undo(session) == HYR_OK);
    assert(hyr_editor_entity_snapshot(session, entity, &snapshot) == HYR_OK);
    assert(snapshot.transform.x == 10 * HYR_Q16_ONE);
    assert(hyr_editor_redo(session) == HYR_OK);
    assert(hyr_editor_entity_snapshot(session, entity, &snapshot) == HYR_OK);
    assert(snapshot.transform.x == 20 * HYR_Q16_ONE);

    memset(pixels, 0, sizeof(pixels));
    assert(hyr_editor_render(
        session, pixels, sizeof(pixels), 128u, 96u, 128u,
        (HyrCamera){0, 0, HYR_Q16_ONE}, UINT32_C(0xff101010)) == HYR_OK);
    assert(pixels[14u * 128u + 20u] == UINT32_C(0xffffd400));

    assert(hyr_editor_world_hash(session, &before_hash) == HYR_OK);
    assert(hyr_editor_scene_save(session, NULL, 0u, &required) == HYR_BUFFER_SMALL);
    assert(required == HYR_SCENE_SAVE_BYTES);
    assert(hyr_editor_scene_save(session, scene, sizeof(scene), &required) == HYR_OK);

    assert(hyr_editor_entity_transform(
        session,
        (HyrTransform){40 * HYR_Q16_ONE, 14 * HYR_Q16_ONE,
                       HYR_Q16_ONE, HYR_Q16_ONE}) == HYR_OK);
    assert(hyr_editor_scene_load(session, scene, required) == HYR_OK);
    assert(hyr_editor_world_hash(session, &after_hash) == HYR_OK);
    assert(before_hash != after_hash);
    assert(hyr_editor_entity_snapshot(session, entity, &snapshot) == HYR_STALE);
    assert(hyr_editor_session_info(session, &info) == HYR_OK);
    assert(info.world_id != entity.world_id && info.entity_count == 1u);

    assert(hyr_editor_advance(
        session, UINT64_C(16666667), 4u, &report, &physics) == HYR_OK);
    assert(report.steps == 1u && report.tick == 1u);

    assert(hyr_editor_new_scene(session) == HYR_OK);
    assert(hyr_editor_session_info(session, &info) == HYR_OK);
    assert(info.entity_count == 0u && info.world_id != entity.world_id);
    assert(hyr_editor_entity_snapshot(session, entity, &snapshot) == HYR_STALE);

    /* 3D authoring lives beside the existing 2D world and has its own
     * validated component/material document and archive path. */
    assert(hyr_editor_scene3d_info(session, &scene3d_info) == HYR_OK);
    assert(scene3d_info.entity_count == 0u && scene3d_info.material_count == 0u);
    material3d.base_color_rgba[0] = 0.8f;
    material3d.base_color_rgba[1] = 0.6f;
    material3d.base_color_rgba[2] = 0.3f;
    material3d.base_color_rgba[3] = 1.0f;
    material3d.emissive_rgb[0] = 0.02f;
    material3d.roughness = 0.42f;
    material3d.metallic = 0.25f;
    material3d.normal_scale = 1.0f;
    assert(hyr_editor_scene3d_material_put(
        session, UINT32_MAX, &material3d, &material3d_index) == HYR_OK);
    assert(material3d_index == 0u);
    assert(hyr_editor_scene3d_entity_create(
        session, 0u, &transform3d, &root3d) == HYR_OK);
    assert(hyr_editor_scene3d_entity_create(
        session, root3d, &transform3d, &child3d) == HYR_OK);
    assert(hyr_editor_scene3d_entity_set_mesh(session, child3d, &mesh3d) == HYR_OK);
    assert(hyr_editor_scene3d_entity_set_camera(session, child3d, &camera3d) == HYR_OK);
    assert(hyr_editor_scene3d_entity_set_light(session, child3d, &light3d) == HYR_OK);
    assert(hyr_editor_scene3d_entity_set_rigid_body(session, child3d, &rigid3d) == HYR_OK);
    assert(hyr_editor_scene3d_history_status(
        session, &can_undo3d, &can_redo3d) == HYR_OK);
    assert(can_undo3d == 1u && can_redo3d == 0u);
    assert(hyr_editor_scene3d_undo(session) == HYR_OK);
    assert(hyr_editor_scene3d_entity_list(
        session, scene3d_entities, 4u, &scene3d_required) == HYR_OK);
    assert((scene3d_entities[1].component_mask &
        HYR_SCENE3D_COMPONENT_RIGID_BODY) == 0u);
    assert(hyr_editor_scene3d_history_status(
        session, &can_undo3d, &can_redo3d) == HYR_OK);
    assert(can_undo3d == 1u && can_redo3d == 1u);
    assert(hyr_editor_scene3d_redo(session) == HYR_OK);
    assert(hyr_editor_scene3d_entity_list(
        session, scene3d_entities, 4u, &scene3d_required) == HYR_OK);
    assert((scene3d_entities[1].component_mask &
        HYR_SCENE3D_COMPONENT_RIGID_BODY) != 0u);
    assert(hyr_editor_scene3d_info(session, &scene3d_info) == HYR_OK);
    assert(scene3d_info.entity_count == 2u && scene3d_info.material_count == 1u);
    assert(hyr_editor_scene3d_entity_list(
        session, scene3d_entities, 4u, &scene3d_required) == HYR_OK);
    assert(scene3d_required == 2u);
    assert(scene3d_entities[1].id == child3d);
    assert(scene3d_entities[1].parent_id == root3d);
    assert(scene3d_entities[1].component_mask ==
        (HYR_SCENE3D_COMPONENT_MESH | HYR_SCENE3D_COMPONENT_CAMERA |
         HYR_SCENE3D_COMPONENT_LIGHT | HYR_SCENE3D_COMPONENT_RIGID_BODY));
    assert(scene3d_entities[1].rigid_body.mass == 2.0f);
    assert(hyr_editor_scene3d_entity_remove(session, root3d) == HYR_BUSY);

    assert(hyr_editor_scene3d_save(
        session, NULL, 0u, &scene3d_required) == HYR_BUFFER_SMALL);
    assert(scene3d_required > HYR_SCENE3D_HEADER_BYTES);
    assert(hyr_editor_scene3d_save(
        session, scene3d_bytes, sizeof(scene3d_bytes), &scene3d_required) == HYR_OK);
    transform3d.position[0] = 15.0f;
    assert(hyr_editor_scene3d_entity_set_transform(
        session, child3d, &transform3d) == HYR_OK);
    assert(hyr_editor_scene3d_load(
        session, scene3d_bytes, scene3d_required) == HYR_OK);
    assert(hyr_editor_scene3d_entity_list(
        session, scene3d_entities, 4u, &scene3d_required) == HYR_OK);
    assert(scene3d_entities[1].transform.position[0] == 0.0f);
    assert(scene3d_entities[1].mesh.mesh_asset == 501u);
    assert(scene3d_entities[1].camera.far_plane == 500.0f);

    camera3d.near_plane = 0.0f;
    assert(hyr_editor_scene3d_entity_set_camera(
        session, child3d, &camera3d) == HYR_INVALID);
    camera3d.near_plane = 0.1f;
    material3d.roughness = 2.0f;
    assert(hyr_editor_scene3d_material_put(
        session, 0u, &material3d, &material3d_index) == HYR_INVALID);
    assert(hyr_editor_scene3d_material_list(
        session, scene3d_materials, 2u, &scene3d_required) == HYR_OK);
    assert(scene3d_required == 1u && scene3d_materials[0].roughness == 0.42f);
    assert(scene3d_materials[0].emissive_rgb[0] == 0.02f);

    assert(hyr_editor_scene3d_entity_clear_component(
        session, child3d, HYR_SCENE3D_COMPONENT_LIGHT) == HYR_OK);
    assert(hyr_editor_scene3d_entity_list(
        session, scene3d_entities, 4u, &scene3d_required) == HYR_OK);
    assert((scene3d_entities[1].component_mask &
        HYR_SCENE3D_COMPONENT_LIGHT) == 0u);
    assert(hyr_editor_scene3d_entity_clear_component(
        session, child3d, HYR_SCENE3D_COMPONENT_LIGHT) == HYR_OK);

    assert(hyr_editor_scene3d_entity_remove(session, child3d) == HYR_OK);
    assert(hyr_editor_scene3d_entity_remove(session, root3d) == HYR_OK);
    assert(hyr_editor_scene3d_entity_remove(session, root3d) == HYR_STALE);
    assert(hyr_editor_scene3d_reset(session) == HYR_OK);
    assert(hyr_editor_scene3d_info(session, &scene3d_info) == HYR_OK);
    assert(scene3d_info.entity_count == 0u && scene3d_info.material_count == 0u);

    assert(hyr_editor_entity_destroy(session, entity) == HYR_STALE);
    assert(hyr_editor_entity_snapshot(session, entity, &snapshot) == HYR_STALE);
    assert(hyr_editor_session_info(session, &info) == HYR_OK);
    assert(info.entity_count == 0u);

    hyr_editor_session_destroy(session);
    puts("HYR editor bridge tests: PASS");
    return 0;
}
