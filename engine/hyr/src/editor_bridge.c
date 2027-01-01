#include "hyr/hyr_editor_bridge.h"

#include <stdlib.h>
#include <string.h>

struct HyrEditorSession {
    HyrWorld world;
    HyrSceneEditor editor;
};

static size_t active_entity_count(const HyrWorld *world)
{
    size_t count = 0u;
    uint32_t index;
    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        if (world->entities[index].active == 1u) ++count;
    }
    return count;
}

uint32_t hyr_editor_bridge_abi_version(void)
{
    return HYR_EDITOR_BRIDGE_ABI_VERSION;
}

HyrStatus hyr_editor_session_create(
    uint64_t world_id,
    uint32_t tick_hz,
    HyrEditorSession **out_session)
{
    HyrEditorSession *session;
    HyrStatus status;

    if (out_session == NULL) return HYR_INVALID;
    *out_session = NULL;
    session = (HyrEditorSession *)calloc(1u, sizeof(*session));
    if (session == NULL) return HYR_CAPACITY;

    status = hyr_world_init(&session->world, world_id, tick_hz);
    if (status == HYR_OK) {
        status = hyr_scene_editor_init(&session->editor, &session->world);
    }
    if (status != HYR_OK) {
        free(session);
        return status;
    }

    *out_session = session;
    return HYR_OK;
}

void hyr_editor_session_destroy(HyrEditorSession *session)
{
    if (session == NULL) return;
    memset(session, 0, sizeof(*session));
    free(session);
}

HyrStatus hyr_editor_new_scene(HyrEditorSession *session)
{
    uint64_t next_world_id;
    uint32_t tick_hz;
    HyrStatus status;

    if (session == NULL) return HYR_INVALID;
    if (session->world.world_id == UINT64_MAX) return HYR_OVERFLOW;

    /* A new scene gets a new world identity so every handle from the old
       document becomes stale even when the same entity slots are reused. */
    next_world_id = session->world.world_id + 1u;
    tick_hz = session->world.tick_hz;
    status = hyr_world_init(&session->world, next_world_id, tick_hz);
    if (status != HYR_OK) return status;
    return hyr_scene_editor_init(&session->editor, &session->world);
}

HyrStatus hyr_editor_session_info(
    const HyrEditorSession *session,
    HyrEditorSessionInfo *out_info)
{
    if (session == NULL || out_info == NULL) return HYR_INVALID;
    out_info->world_id = session->world.world_id;
    out_info->tick = session->world.tick;
    out_info->tick_hz = session->world.tick_hz;
    out_info->entity_count = (uint32_t)active_entity_count(&session->world);
    return HYR_OK;
}

HyrStatus hyr_editor_world_hash(
    const HyrEditorSession *session,
    uint64_t *out_hash)
{
    if (session == NULL) return HYR_INVALID;
    return hyr_world_state_hash(&session->world, out_hash);
}

HyrStatus hyr_editor_entity_create(
    HyrEditorSession *session,
    int32_t x_q16,
    int32_t y_q16,
    int32_t width,
    int32_t height,
    int32_t layer,
    uint32_t color_argb,
    HyrHandle *out_handle)
{
    HyrHandle handle;
    HyrStatus status;

    if (session == NULL || out_handle == NULL ||
        width <= 0 || height <= 0 ||
        width > (int32_t)HYR_MAX_TEXTURE_DIMENSION ||
        height > (int32_t)HYR_MAX_TEXTURE_DIMENSION) {
        return HYR_INVALID;
    }

    status = hyr_entity_create(&session->world, &handle);
    if (status != HYR_OK) return status;

    status = hyr_transform_set(
        &session->world, handle,
        (HyrTransform){x_q16, y_q16, HYR_Q16_ONE, HYR_Q16_ONE});
    if (status == HYR_OK) {
        status = hyr_sprite_set(
            &session->world, handle,
            (HyrSprite){
                color_argb, width, height, layer,
                0u, 0u, 0u, 0u, 0u, 0u
            });
    }
    if (status == HYR_OK) {
        status = hyr_scene_editor_select(&session->editor, handle);
    }
    if (status != HYR_OK) {
        (void)hyr_entity_destroy(&session->world, handle);
        return status;
    }

    *out_handle = handle;
    return HYR_OK;
}

HyrStatus hyr_editor_entity_destroy(
    HyrEditorSession *session,
    HyrHandle handle)
{
    HyrStatus status;
    if (session == NULL) return HYR_INVALID;
    status = hyr_entity_destroy(&session->world, handle);
    if (status != HYR_OK) return status;

    if (session->editor.selected.world_id == handle.world_id &&
        session->editor.selected.index == handle.index &&
        session->editor.selected.generation == handle.generation) {
        memset(&session->editor.selected, 0, sizeof(session->editor.selected));
    }
    /* History entries referencing a removed entity must never become undoable. */
    memset(session->editor.history, 0, sizeof(session->editor.history));
    session->editor.history_count = 0u;
    session->editor.history_cursor = 0u;
    return HYR_OK;
}

HyrStatus hyr_editor_entity_select(
    HyrEditorSession *session,
    HyrHandle handle)
{
    if (session == NULL) return HYR_INVALID;
    return hyr_scene_editor_select(&session->editor, handle);
}

HyrStatus hyr_editor_entity_transform(
    HyrEditorSession *session,
    HyrTransform transform)
{
    if (session == NULL) return HYR_INVALID;
    return hyr_scene_editor_transform(&session->editor, transform);
}

static void copy_entity_info(
    const HyrWorld *world,
    uint32_t index,
    HyrEditorEntityInfo *out_info)
{
    const HyrEntity *entity = &world->entities[index];
    out_info->index = index;
    out_info->generation = entity->generation;
    out_info->flags = entity->flags;
    out_info->transform = entity->transform;
    out_info->sprite = entity->sprite;
}

HyrStatus hyr_editor_entity_snapshot(
    const HyrEditorSession *session,
    HyrHandle handle,
    HyrEditorEntityInfo *out_info)
{
    if (session == NULL || out_info == NULL) return HYR_INVALID;
    if (handle.world_id != session->world.world_id ||
        handle.index >= HYR_MAX_ENTITIES ||
        handle.generation == 0u ||
        session->world.entities[handle.index].active != 1u ||
        session->world.entities[handle.index].generation != handle.generation) {
        return HYR_STALE;
    }
    copy_entity_info(&session->world, handle.index, out_info);
    return HYR_OK;
}

HyrStatus hyr_editor_entity_list(
    const HyrEditorSession *session,
    HyrEditorEntityInfo *out_entities,
    size_t capacity,
    size_t *out_required)
{
    size_t required;
    size_t written = 0u;
    uint32_t index;

    if (session == NULL || out_required == NULL) return HYR_INVALID;
    required = active_entity_count(&session->world);
    *out_required = required;
    if (capacity < required || (required != 0u && out_entities == NULL)) {
        return HYR_BUFFER_SMALL;
    }

    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        if (session->world.entities[index].active == 1u) {
            copy_entity_info(&session->world, index, &out_entities[written]);
            ++written;
        }
    }
    return HYR_OK;
}

HyrStatus hyr_editor_undo(HyrEditorSession *session)
{
    if (session == NULL) return HYR_INVALID;
    return hyr_scene_editor_undo(&session->editor);
}

HyrStatus hyr_editor_redo(HyrEditorSession *session)
{
    if (session == NULL) return HYR_INVALID;
    return hyr_scene_editor_redo(&session->editor);
}

HyrStatus hyr_editor_scene_save(
    const HyrEditorSession *session,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_required)
{
    if (session == NULL) return HYR_INVALID;
    return hyr_scene_save(&session->world, output, output_capacity, out_required);
}

HyrStatus hyr_editor_scene_load(
    HyrEditorSession *session,
    const uint8_t *encoded,
    size_t encoded_bytes)
{
    HyrWorld staged;
    uint64_t next_world_id;
    uint64_t state_hash;
    HyrStatus status;

    if (session == NULL || encoded == NULL) return HYR_INVALID;
    if (session->world.world_id == UINT64_MAX) return HYR_OVERFLOW;

    /* Load transactionally, then rotate the document identity. Old handles
       must never become valid merely because a saved slot/generation returns. */
    next_world_id = session->world.world_id + 1u;
    staged = session->world;
    status = hyr_scene_load(&staged, encoded, encoded_bytes, staged.world_id);
    if (status != HYR_OK) return status;

    staged.world_id = next_world_id;
    status = hyr_world_state_hash(&staged, &state_hash);
    if (status != HYR_OK) return status;
    (void)state_hash;

    session->world = staged;
    return hyr_scene_editor_init(&session->editor, &session->world);
}

HyrStatus hyr_editor_advance(
    HyrEditorSession *session,
    uint64_t elapsed_ns,
    uint32_t max_steps,
    HyrReport *out_report,
    HyrPhysicsReport *out_physics_report)
{
    if (session == NULL || out_report == NULL || out_physics_report == NULL) {
        return HYR_INVALID;
    }
    return hyr_physics_advance(
        &session->world,
        elapsed_ns,
        max_steps,
        4u,
        0,
        HYR_Q16_ONE * 4 / 5,
        out_report,
        out_physics_report);
}

HyrStatus hyr_editor_render(
    const HyrEditorSession *session,
    uint32_t *pixels,
    size_t buffer_bytes,
    uint32_t width,
    uint32_t height,
    uint32_t pitch_pixels,
    HyrCamera camera,
    uint32_t clear_argb)
{
    HyrSurface surface;
    if (session == NULL || pixels == NULL) return HYR_INVALID;
    surface = (HyrSurface){pixels, buffer_bytes, width, height, pitch_pixels};
    return hyr_render(&session->world, surface, camera, clear_argb);
}
