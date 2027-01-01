#include "hyr/hyr_editor_bridge.h"
#include "hyr/hyr_scene3d.h"

#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(HyrScene3DTransform) == 40u, "3D transform ABI layout changed");
_Static_assert(sizeof(HyrScene3DMaterial) == 80u, "3D material ABI layout changed");
_Static_assert(sizeof(HyrScene3DEntity) == 192u, "3D entity ABI layout changed");

#define HYR_EDITOR_SCENE3D_HISTORY_CAPACITY 32u

struct HyrEditorSession {
    HyrWorld world;
    HyrSceneEditor editor;
    HyrScene3DDocument scene3d;
    HyrScene3DDocument scene3d_undo[HYR_EDITOR_SCENE3D_HISTORY_CAPACITY];
    HyrScene3DDocument scene3d_redo[HYR_EDITOR_SCENE3D_HISTORY_CAPACITY];
    uint32_t scene3d_undo_count;
    uint32_t scene3d_redo_count;
    uint64_t next_scene3d_entity_id;
};

static void scene3d_clear_history(HyrEditorSession *session)
{
    session->scene3d_undo_count = 0u;
    session->scene3d_redo_count = 0u;
}

static void scene3d_push_history(
    HyrScene3DDocument *history,
    uint32_t *count,
    const HyrScene3DDocument *document)
{
    if (*count == HYR_EDITOR_SCENE3D_HISTORY_CAPACITY) {
        memmove(&history[0], &history[1],
            (HYR_EDITOR_SCENE3D_HISTORY_CAPACITY - 1u) * sizeof(history[0]));
        --*count;
    }
    history[*count] = *document;
    ++*count;
}

static void scene3d_commit(
    HyrEditorSession *session,
    const HyrScene3DDocument *next_document)
{
    scene3d_push_history(session->scene3d_undo,
        &session->scene3d_undo_count, &session->scene3d);
    session->scene3d = *next_document;
    session->scene3d_redo_count = 0u;
}

static void scene3d_refresh_next_entity_id(HyrEditorSession *session)
{
    uint64_t next_id = session->next_scene3d_entity_id;
    uint32_t index;
    /* IDs are monotonic for the lifetime of the editor session. Undo must
     * not make an ID reusable while stale UI references may still exist. */
    if (next_id == 0u) return;
    for (index = 0u; index < session->scene3d.entity_count; ++index) {
        uint64_t id = session->scene3d.entities[index].id;
        if (id >= next_id) {
            if (id == UINT64_MAX) {
                next_id = 0u;
                break;
            }
            next_id = id + 1u;
        }
    }
    session->next_scene3d_entity_id = next_id;
}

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
    if (status == HYR_OK) {
        hyr_scene3d_init(&session->scene3d, world_id, tick_hz);
        session->next_scene3d_entity_id = 1u;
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
    status = hyr_scene_editor_init(&session->editor, &session->world);
    if (status != HYR_OK) return status;
    hyr_scene3d_init(&session->scene3d, next_world_id, tick_hz);
    session->next_scene3d_entity_id = 1u;
    scene3d_clear_history(session);
    return HYR_OK;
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


static int find_scene3d_entity(
    const HyrScene3DDocument *document, uint64_t entity_id) {
    uint32_t index;
    for (index = 0u; index < document->entity_count; ++index) {
        if (document->entities[index].id == entity_id) return (int)index;
    }
    return -1;
}

static HyrStatus map_scene3d_status(HyrScene3DStatus status) {
    switch (status) {
    case HYR_SCENE3D_OK: return HYR_OK;
    case HYR_SCENE3D_BUFFER_SMALL: return HYR_BUFFER_SMALL;
    case HYR_SCENE3D_CAPACITY: return HYR_CAPACITY;
    case HYR_SCENE3D_INVALID:
    case HYR_SCENE3D_CORRUPT:
    case HYR_SCENE3D_UNSUPPORTED_VERSION:
    default: return HYR_INVALID;
    }
}

static HyrStatus validate_scene3d_candidate(
    const HyrScene3DDocument *candidate) {
    return map_scene3d_status(hyr_scene3d_validate(candidate));
}

HyrStatus hyr_editor_scene3d_info(
    const HyrEditorSession *session,
    HyrEditorScene3DInfo *out_info) {
    if (session == NULL || out_info == NULL) return HYR_INVALID;
    out_info->scene_id = session->scene3d.scene_id;
    out_info->tick_hz = session->scene3d.tick_hz;
    out_info->entity_count = session->scene3d.entity_count;
    out_info->material_count = session->scene3d.material_count;
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_reset(HyrEditorSession *session) {
    uint64_t next_scene_id;
    if (session == NULL || session->scene3d.scene_id == UINT64_MAX) return HYR_INVALID;
    next_scene_id = session->scene3d.scene_id + 1u;
    HyrScene3DDocument staged;
    hyr_scene3d_init(&staged, next_scene_id, session->world.tick_hz);
    scene3d_commit(session, &staged);
    session->next_scene3d_entity_id = 1u;
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_history_status(
    const HyrEditorSession *session,
    uint32_t *out_can_undo,
    uint32_t *out_can_redo)
{
    if (session == NULL || out_can_undo == NULL || out_can_redo == NULL) {
        return HYR_INVALID;
    }
    *out_can_undo = (uint32_t)(session->scene3d_undo_count != 0u);
    *out_can_redo = (uint32_t)(session->scene3d_redo_count != 0u);
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_undo(HyrEditorSession *session)
{
    if (session == NULL) return HYR_INVALID;
    if (session->scene3d_undo_count == 0u) return HYR_STALE;
    scene3d_push_history(session->scene3d_redo,
        &session->scene3d_redo_count, &session->scene3d);
    session->scene3d = session->scene3d_undo[--session->scene3d_undo_count];
    scene3d_refresh_next_entity_id(session);
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_redo(HyrEditorSession *session)
{
    if (session == NULL) return HYR_INVALID;
    if (session->scene3d_redo_count == 0u) return HYR_STALE;
    scene3d_push_history(session->scene3d_undo,
        &session->scene3d_undo_count, &session->scene3d);
    session->scene3d = session->scene3d_redo[--session->scene3d_redo_count];
    scene3d_refresh_next_entity_id(session);
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_entity_list(
    const HyrEditorSession *session,
    HyrScene3DEntity *out_entities,
    size_t capacity,
    size_t *out_required) {
    size_t required;
    if (session == NULL || out_required == NULL) return HYR_INVALID;
    required = (size_t)session->scene3d.entity_count;
    *out_required = required;
    if (capacity < required || (required != 0u && out_entities == NULL)) {
        return HYR_BUFFER_SMALL;
    }
    if (required != 0u) {
        memcpy(out_entities, session->scene3d.entities,
            required * sizeof(session->scene3d.entities[0]));
    }
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_entity_create(
    HyrEditorSession *session,
    uint64_t parent_id,
    const HyrScene3DTransform *transform,
    uint64_t *out_entity_id) {
    HyrScene3DDocument staged;
    HyrScene3DEntity *entity;
    HyrStatus status;
    if (session == NULL || transform == NULL || out_entity_id == NULL) {
        return HYR_INVALID;
    }
    if (session->scene3d.entity_count >= HYR_SCENE3D_MAX_ENTITIES ||
        session->next_scene3d_entity_id == 0u) return HYR_CAPACITY;
    if (parent_id != 0u && find_scene3d_entity(&session->scene3d, parent_id) < 0) {
        return HYR_STALE;
    }

    staged = session->scene3d;
    entity = &staged.entities[staged.entity_count];
    memset(entity, 0, sizeof(*entity));
    entity->id = session->next_scene3d_entity_id;
    entity->parent_id = parent_id;
    entity->generation = 1u;
    entity->transform = *transform;
    ++staged.entity_count;
    status = validate_scene3d_candidate(&staged);
    if (status != HYR_OK) return status;

    scene3d_commit(session, &staged);
    *out_entity_id = entity->id;
    if (session->next_scene3d_entity_id == UINT64_MAX) {
        session->next_scene3d_entity_id = 0u;
    } else {
        ++session->next_scene3d_entity_id;
    }
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_entity_set_transform(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DTransform *transform) {
    HyrScene3DDocument staged;
    int index;
    HyrStatus status;
    if (session == NULL || transform == NULL || entity_id == 0u) return HYR_INVALID;
    index = find_scene3d_entity(&session->scene3d, entity_id);
    if (index < 0) return HYR_STALE;
    staged = session->scene3d;
    staged.entities[(uint32_t)index].transform = *transform;
    status = validate_scene3d_candidate(&staged);
    if (status == HYR_OK) scene3d_commit(session, &staged);
    return status;
}

HyrStatus hyr_editor_scene3d_entity_set_mesh(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DMeshComponent *mesh) {
    HyrScene3DDocument staged;
    int index;
    HyrStatus status;
    if (session == NULL || mesh == NULL || entity_id == 0u) return HYR_INVALID;
    index = find_scene3d_entity(&session->scene3d, entity_id);
    if (index < 0) return HYR_STALE;
    staged = session->scene3d;
    staged.entities[(uint32_t)index].mesh = *mesh;
    staged.entities[(uint32_t)index].component_mask |= HYR_SCENE3D_COMPONENT_MESH;
    status = validate_scene3d_candidate(&staged);
    if (status == HYR_OK) scene3d_commit(session, &staged);
    return status;
}

HyrStatus hyr_editor_scene3d_entity_set_camera(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DCameraComponent *camera) {
    HyrScene3DDocument staged;
    int index;
    HyrStatus status;
    if (session == NULL || camera == NULL || entity_id == 0u) return HYR_INVALID;
    index = find_scene3d_entity(&session->scene3d, entity_id);
    if (index < 0) return HYR_STALE;
    staged = session->scene3d;
    staged.entities[(uint32_t)index].camera = *camera;
    staged.entities[(uint32_t)index].component_mask |= HYR_SCENE3D_COMPONENT_CAMERA;
    status = validate_scene3d_candidate(&staged);
    if (status == HYR_OK) scene3d_commit(session, &staged);
    return status;
}

HyrStatus hyr_editor_scene3d_entity_set_light(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DLightComponent *light) {
    HyrScene3DDocument staged;
    int index;
    HyrStatus status;
    if (session == NULL || light == NULL || entity_id == 0u) return HYR_INVALID;
    index = find_scene3d_entity(&session->scene3d, entity_id);
    if (index < 0) return HYR_STALE;
    staged = session->scene3d;
    staged.entities[(uint32_t)index].light = *light;
    staged.entities[(uint32_t)index].component_mask |= HYR_SCENE3D_COMPONENT_LIGHT;
    status = validate_scene3d_candidate(&staged);
    if (status == HYR_OK) scene3d_commit(session, &staged);
    return status;
}

HyrStatus hyr_editor_scene3d_entity_set_rigid_body(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DRigidBodyComponent *rigid_body) {
    HyrScene3DDocument staged;
    int index;
    HyrStatus status;
    if (session == NULL || rigid_body == NULL || entity_id == 0u) return HYR_INVALID;
    index = find_scene3d_entity(&session->scene3d, entity_id);
    if (index < 0) return HYR_STALE;
    staged = session->scene3d;
    staged.entities[(uint32_t)index].rigid_body = *rigid_body;
    staged.entities[(uint32_t)index].component_mask |= HYR_SCENE3D_COMPONENT_RIGID_BODY;
    status = validate_scene3d_candidate(&staged);
    if (status == HYR_OK) scene3d_commit(session, &staged);
    return status;
}

HyrStatus hyr_editor_scene3d_entity_clear_component(
    HyrEditorSession *session,
    uint64_t entity_id,
    uint32_t component_bit) {
    HyrScene3DDocument staged;
    HyrScene3DEntity *entity;
    int index;
    if (session == NULL || entity_id == 0u ||
        component_bit == 0u ||
        (component_bit & (component_bit - 1u)) != 0u ||
        (component_bit & (HYR_SCENE3D_COMPONENT_MESH |
            HYR_SCENE3D_COMPONENT_CAMERA | HYR_SCENE3D_COMPONENT_LIGHT |
            HYR_SCENE3D_COMPONENT_RIGID_BODY)) == 0u) return HYR_INVALID;
    index = find_scene3d_entity(&session->scene3d, entity_id);
    if (index < 0) return HYR_STALE;
    staged = session->scene3d;
    entity = &staged.entities[(uint32_t)index];
    entity->component_mask &= ~component_bit;
    if (component_bit == HYR_SCENE3D_COMPONENT_MESH) {
        memset(&entity->mesh, 0, sizeof(entity->mesh));
    } else if (component_bit == HYR_SCENE3D_COMPONENT_CAMERA) {
        memset(&entity->camera, 0, sizeof(entity->camera));
    } else if (component_bit == HYR_SCENE3D_COMPONENT_LIGHT) {
        memset(&entity->light, 0, sizeof(entity->light));
    } else {
        memset(&entity->rigid_body, 0, sizeof(entity->rigid_body));
    }
    if (validate_scene3d_candidate(&staged) != HYR_OK) return HYR_INVALID;
    scene3d_commit(session, &staged);
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_entity_remove(
    HyrEditorSession *session,
    uint64_t entity_id) {
    HyrScene3DDocument staged;
    uint32_t index;
    if (session == NULL || entity_id == 0u) return HYR_INVALID;
    const int found = find_scene3d_entity(&session->scene3d, entity_id);
    if (found < 0) return HYR_STALE;
    index = (uint32_t)found;
    for (uint32_t child = 0u; child < session->scene3d.entity_count; ++child) {
        if (session->scene3d.entities[child].parent_id == entity_id) return HYR_BUSY;
    }
    staged = session->scene3d;
    for (; index + 1u < staged.entity_count; ++index) {
        staged.entities[index] = staged.entities[index + 1u];
    }
    --staged.entity_count;
    memset(&staged.entities[staged.entity_count], 0,
        sizeof(staged.entities[staged.entity_count]));
    if (validate_scene3d_candidate(&staged) != HYR_OK) return HYR_INVALID;
    scene3d_commit(session, &staged);
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_material_list(
    const HyrEditorSession *session,
    HyrScene3DMaterial *out_materials,
    size_t capacity,
    size_t *out_required) {
    size_t required;
    if (session == NULL || out_required == NULL) return HYR_INVALID;
    required = (size_t)session->scene3d.material_count;
    *out_required = required;
    if (capacity < required || (required != 0u && out_materials == NULL)) {
        return HYR_BUFFER_SMALL;
    }
    if (required != 0u) {
        memcpy(out_materials, session->scene3d.materials,
            required * sizeof(session->scene3d.materials[0]));
    }
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_material_put(
    HyrEditorSession *session,
    uint32_t material_index,
    const HyrScene3DMaterial *material,
    uint32_t *out_index) {
    HyrScene3DDocument staged;
    uint32_t target;
    HyrStatus status;
    if (session == NULL || material == NULL || out_index == NULL) return HYR_INVALID;
    staged = session->scene3d;
    if (material_index == UINT32_MAX) {
        if (staged.material_count >= HYR_SCENE3D_MAX_MATERIALS) return HYR_CAPACITY;
        target = staged.material_count;
        ++staged.material_count;
    } else {
        if (material_index >= staged.material_count) return HYR_INVALID;
        target = material_index;
    }
    staged.materials[target] = *material;
    status = validate_scene3d_candidate(&staged);
    if (status != HYR_OK) return status;
    scene3d_commit(session, &staged);
    *out_index = target;
    return HYR_OK;
}

HyrStatus hyr_editor_scene3d_save(
    const HyrEditorSession *session,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_required) {
    if (session == NULL) return HYR_INVALID;
    return map_scene3d_status(hyr_scene3d_encode(
        &session->scene3d, output, output_capacity, out_required));
}

HyrStatus hyr_editor_scene3d_load(
    HyrEditorSession *session,
    const uint8_t *encoded,
    size_t encoded_bytes) {
    HyrScene3DDocument staged;
    uint64_t next_id = 1u;
    if (session == NULL || encoded == NULL) return HYR_INVALID;
    HyrScene3DStatus status =
        hyr_scene3d_decode(&staged, encoded, encoded_bytes);
    if (status != HYR_SCENE3D_OK) return map_scene3d_status(status);
    for (uint32_t index = 0u; index < staged.entity_count; ++index) {
        if (staged.entities[index].id >= next_id) {
            if (staged.entities[index].id == UINT64_MAX) return HYR_CAPACITY;
            next_id = staged.entities[index].id + 1u;
        }
    }
    scene3d_commit(session, &staged);
    session->next_scene3d_entity_id = next_id;
    return HYR_OK;
}
