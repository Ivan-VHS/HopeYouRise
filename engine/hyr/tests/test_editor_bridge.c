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

    assert(hyr_editor_entity_destroy(session, entity) == HYR_STALE);
    assert(hyr_editor_entity_snapshot(session, entity, &snapshot) == HYR_STALE);
    assert(hyr_editor_session_info(session, &info) == HYR_OK);
    assert(info.entity_count == 0u);

    hyr_editor_session_destroy(session);
    puts("HYR editor bridge tests: PASS");
    return 0;
}
