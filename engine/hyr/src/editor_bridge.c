#include "hyr/hyr_editor_bridge.h"

#include <stdlib.h>
#include <string.h>

struct HyrEditorSession {
    HyrWorld world;
    HyrSceneEditor editor;
    HyrVfxSystem vfx;
    HyrVfxEmitterHandle preview_emitter;
    uint8_t preview_emitter_valid;
    uint8_t reserved[3];
};

static HyrStatus map_vfx_status(HyrVfxStatus status)
{
    switch (status) {
    case HYR_VFX_OK: return HYR_OK;
    case HYR_VFX_INVALID: return HYR_INVALID;
    case HYR_VFX_CAPACITY: return HYR_CAPACITY;
    case HYR_VFX_STALE: return HYR_STALE;
    case HYR_VFX_BUFFER_SMALL: return HYR_BUFFER_SMALL;
    case HYR_VFX_OVERFLOW: return HYR_OVERFLOW;
    case HYR_VFX_NOT_FOUND: return HYR_INVALID;
    default: return HYR_INVALID;
    }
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
        status = map_vfx_status(hyr_vfx_init(
            &session->vfx, tick_hz, world_id ^ UINT64_C(0x4859525f56465831)));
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
    status = map_vfx_status(hyr_vfx_init(
        &session->vfx, tick_hz, next_world_id ^ UINT64_C(0x4859525f56465831)));
    if (status == HYR_OK) session->preview_emitter_valid = 0u;
    return status;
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
    status = hyr_scene_editor_init(&session->editor, &session->world);
    if (status != HYR_OK) return status;
    status = map_vfx_status(hyr_vfx_init(
        &session->vfx, session->world.tick_hz,
        session->world.world_id ^ UINT64_C(0x4859525f56465831)));
    if (status == HYR_OK) session->preview_emitter_valid = 0u;
    return status;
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
    HyrStatus status = hyr_physics_advance(
        &session->world,
        elapsed_ns,
        max_steps,
        4u,
        0,
        HYR_Q16_ONE * 4 / 5,
        out_report,
        out_physics_report);
    if (status != HYR_OK) return status;

    /* Presentation effects cannot veto a committed gameplay/world advance. */
    if (hyr_vfx_step(&session->vfx, out_report->steps) != HYR_VFX_OK) {
        hyr_vfx_clear(&session->vfx);
        session->preview_emitter_valid = 0u;
    }
    return HYR_OK;
}

static uint32_t blend_particle_argb(uint32_t destination, uint32_t source)
{
    const uint32_t source_alpha = source >> 24;
    const uint32_t destination_alpha = destination >> 24;
    const uint32_t inverse_alpha = 255u - source_alpha;
    const uint32_t output_alpha = source_alpha +
        (destination_alpha * inverse_alpha + 127u) / 255u;
    uint32_t red_premultiplied;
    uint32_t green_premultiplied;
    uint32_t blue_premultiplied;

    if (output_alpha == 0u) return 0u;
    red_premultiplied = ((source >> 16) & 255u) * source_alpha +
        ((((destination >> 16) & 255u) * destination_alpha * inverse_alpha + 127u) / 255u);
    green_premultiplied = ((source >> 8) & 255u) * source_alpha +
        ((((destination >> 8) & 255u) * destination_alpha * inverse_alpha + 127u) / 255u);
    blue_premultiplied = (source & 255u) * source_alpha +
        (((destination & 255u) * destination_alpha * inverse_alpha + 127u) / 255u);
    return (output_alpha << 24) |
        (((red_premultiplied + output_alpha / 2u) / output_alpha) << 16) |
        (((green_premultiplied + output_alpha / 2u) / output_alpha) << 8) |
        ((blue_premultiplied + output_alpha / 2u) / output_alpha);
}

static void render_particle_square(
    HyrSurface destination, int64_t x, int64_t y, int64_t size, uint32_t color)
{
    const int64_t left = x < 0 ? 0 : x;
    const int64_t top = y < 0 ? 0 : y;
    const int64_t right = x + size > destination.width
        ? destination.width : x + size;
    const int64_t bottom = y + size > destination.height
        ? destination.height : y + size;
    if (left >= right || top >= bottom) return;
    for (int64_t py = top; py < bottom; ++py) {
        for (int64_t px = left; px < right; ++px) {
            const size_t offset = (size_t)py * destination.pitch_pixels + (size_t)px;
            destination.pixels[offset] =
                blend_particle_argb(destination.pixels[offset], color);
        }
    }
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
    HyrParticleDraw draws[HYR_PARTICLE_MAX_CAPACITY];
    size_t draw_count = 0u;
    HyrStatus status;
    if (session == NULL || pixels == NULL) return HYR_INVALID;
    surface = (HyrSurface){pixels, buffer_bytes, width, height, pitch_pixels};
    status = hyr_render(&session->world, surface, camera, clear_argb);
    if (status != HYR_OK) return status;

    if (hyr_vfx_build_draw_list(
        &session->vfx, draws, HYR_PARTICLE_MAX_CAPACITY, &draw_count) == HYR_VFX_OK) {
        for (size_t i = 0u; i < draw_count; ++i) {
            const HyrParticleDraw *particle = &draws[i];
            int64_t size = (int64_t)particle->size_q16 * camera.zoom /
                ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE);
            int64_t x;
            int64_t y;
            if (size < 1) size = 1;
            if (size > 32768) continue;
            x = ((int64_t)particle->x_q16 - camera.x) * camera.zoom /
                ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - size / 2;
            y = ((int64_t)particle->y_q16 - camera.y) * camera.zoom /
                ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - size / 2;
            render_particle_square(surface, x, y, size, particle->color_argb);
        }
    }
    return HYR_OK;
}

HyrStatus hyr_editor_vfx_emit_burst(
    HyrEditorSession *session, const HyrVfxEmitterConfig *config, uint32_t count)
{
    if (session == NULL) return HYR_INVALID;
    return map_vfx_status(hyr_vfx_emit_burst(&session->vfx, config, count));
}

HyrStatus hyr_editor_vfx_stream_start(
    HyrEditorSession *session, const HyrVfxEmitterConfig *config)
{
    HyrVfxEmitterConfig enabled_config;
    HyrVfxStatus status;
    if (session == NULL || config == NULL) return HYR_INVALID;
    enabled_config = *config;
    enabled_config.enabled = 1u;

    if (session->preview_emitter_valid == 1u) {
        status = hyr_vfx_emitter_update(
            &session->vfx, session->preview_emitter, &enabled_config);
        if (status != HYR_VFX_OK) {
            session->preview_emitter_valid = 0u;
            return map_vfx_status(status);
        }
        return map_vfx_status(hyr_vfx_emitter_set_enabled(
            &session->vfx, session->preview_emitter, 1));
    }

    status = hyr_vfx_emitter_create(
        &session->vfx, &enabled_config, &session->preview_emitter);
    if (status != HYR_VFX_OK) return map_vfx_status(status);
    session->preview_emitter_valid = 1u;
    return HYR_OK;
}

HyrStatus hyr_editor_vfx_stream_stop(HyrEditorSession *session)
{
    if (session == NULL) return HYR_INVALID;
    if (session->preview_emitter_valid == 0u) return HYR_OK;
    return map_vfx_status(hyr_vfx_emitter_set_enabled(
        &session->vfx, session->preview_emitter, 0));
}

HyrStatus hyr_editor_vfx_get_info(
    const HyrEditorSession *session, HyrVfxInfo *out_info)
{
    if (session == NULL) return HYR_INVALID;
    return map_vfx_status(hyr_vfx_get_info(&session->vfx, out_info));
}

HyrStatus hyr_editor_vfx_clear(HyrEditorSession *session)
{
    if (session == NULL) return HYR_INVALID;
    hyr_vfx_clear(&session->vfx);
    session->preview_emitter_valid = 0u;
    return HYR_OK;
}
