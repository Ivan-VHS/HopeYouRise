#ifndef HYR_EDITOR_BRIDGE_H
#define HYR_EDITOR_BRIDGE_H

#include "hyr/hyr_physics.h"
#include "hyr/hyr_scene.h"
#include "hyr/hyr_scene3d.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_EDITOR_BRIDGE_ABI_VERSION 1u

typedef struct HyrEditorSession HyrEditorSession;

typedef struct HyrEditorSessionInfo {
    uint64_t world_id;
    uint64_t tick;
    uint32_t tick_hz;
    uint32_t entity_count;
} HyrEditorSessionInfo;

typedef struct HyrEditorScene3DInfo {
    uint64_t scene_id;
    uint32_t tick_hz;
    uint32_t entity_count;
    uint32_t material_count;
} HyrEditorScene3DInfo;

typedef struct HyrEditorEntityInfo {
    uint32_t index;
    uint32_t generation;
    uint32_t flags;
    HyrTransform transform;
    HyrSprite sprite;
} HyrEditorEntityInfo;

/*
 * Editor integration surface.
 *
 * The host allocates one session during editor startup and destroys it when
 * the document closes. Calls are synchronous. No function starts a thread,
 * accesses files/devices, performs audio work, or enters an OS privilege zone.
 * Scene bytes, image pixels and render targets remain caller-owned.
 */
uint32_t hyr_editor_bridge_abi_version(void);

HyrStatus hyr_editor_session_create(
    uint64_t world_id,
    uint32_t tick_hz,
    HyrEditorSession **out_session);
void hyr_editor_session_destroy(HyrEditorSession *session);

HyrStatus hyr_editor_new_scene(HyrEditorSession *session);

HyrStatus hyr_editor_session_info(
    const HyrEditorSession *session,
    HyrEditorSessionInfo *out_info);
HyrStatus hyr_editor_world_hash(
    const HyrEditorSession *session,
    uint64_t *out_hash);

HyrStatus hyr_editor_entity_create(
    HyrEditorSession *session,
    int32_t x_q16,
    int32_t y_q16,
    int32_t width,
    int32_t height,
    int32_t layer,
    uint32_t color_argb,
    HyrHandle *out_handle);
HyrStatus hyr_editor_entity_destroy(
    HyrEditorSession *session,
    HyrHandle handle);
HyrStatus hyr_editor_entity_select(
    HyrEditorSession *session,
    HyrHandle handle);
HyrStatus hyr_editor_entity_transform(
    HyrEditorSession *session,
    HyrTransform transform);
HyrStatus hyr_editor_entity_snapshot(
    const HyrEditorSession *session,
    HyrHandle handle,
    HyrEditorEntityInfo *out_info);
HyrStatus hyr_editor_entity_list(
    const HyrEditorSession *session,
    HyrEditorEntityInfo *out_entities,
    size_t capacity,
    size_t *out_required);

HyrStatus hyr_editor_undo(HyrEditorSession *session);
HyrStatus hyr_editor_redo(HyrEditorSession *session);

HyrStatus hyr_editor_scene_save(
    const HyrEditorSession *session,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_required);
HyrStatus hyr_editor_scene_load(
    HyrEditorSession *session,
    const uint8_t *encoded,
    size_t encoded_bytes);

/* Fixed-step simulation and CPU reference rendering are explicit host calls. */
HyrStatus hyr_editor_advance(
    HyrEditorSession *session,
    uint64_t elapsed_ns,
    uint32_t max_steps,
    HyrReport *out_report,
    HyrPhysicsReport *out_physics_report);
HyrStatus hyr_editor_render(
    const HyrEditorSession *session,
    uint32_t *pixels,
    size_t buffer_bytes,
    uint32_t width,
    uint32_t height,
    uint32_t pitch_pixels,
    HyrCamera camera,
    uint32_t clear_argb);

/* Versioned 3D authoring document. Component setters validate a staged copy
 * before committing. Entity and material list APIs never partially write.
 * Material index UINT32_MAX appends a new material; any other index replaces
 * the existing slot. */
HyrStatus hyr_editor_scene3d_info(
    const HyrEditorSession *session,
    HyrEditorScene3DInfo *out_info);
HyrStatus hyr_editor_scene3d_reset(HyrEditorSession *session);
HyrStatus hyr_editor_scene3d_history_status(
    const HyrEditorSession *session,
    uint32_t *out_can_undo,
    uint32_t *out_can_redo);
HyrStatus hyr_editor_scene3d_undo(HyrEditorSession *session);
HyrStatus hyr_editor_scene3d_redo(HyrEditorSession *session);
HyrStatus hyr_editor_scene3d_entity_list(
    const HyrEditorSession *session,
    HyrScene3DEntity *out_entities,
    size_t capacity,
    size_t *out_required);
HyrStatus hyr_editor_scene3d_entity_create(
    HyrEditorSession *session,
    uint64_t parent_id,
    const HyrScene3DTransform *transform,
    uint64_t *out_entity_id);
HyrStatus hyr_editor_scene3d_entity_set_transform(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DTransform *transform);
HyrStatus hyr_editor_scene3d_entity_set_mesh(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DMeshComponent *mesh);
HyrStatus hyr_editor_scene3d_entity_set_camera(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DCameraComponent *camera);
HyrStatus hyr_editor_scene3d_entity_set_light(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DLightComponent *light);
HyrStatus hyr_editor_scene3d_entity_set_rigid_body(
    HyrEditorSession *session,
    uint64_t entity_id,
    const HyrScene3DRigidBodyComponent *rigid_body);
HyrStatus hyr_editor_scene3d_entity_clear_component(
    HyrEditorSession *session,
    uint64_t entity_id,
    uint32_t component_bit);
HyrStatus hyr_editor_scene3d_entity_remove(
    HyrEditorSession *session,
    uint64_t entity_id);
HyrStatus hyr_editor_scene3d_material_list(
    const HyrEditorSession *session,
    HyrScene3DMaterial *out_materials,
    size_t capacity,
    size_t *out_required);
HyrStatus hyr_editor_scene3d_material_put(
    HyrEditorSession *session,
    uint32_t material_index,
    const HyrScene3DMaterial *material,
    uint32_t *out_index);
HyrStatus hyr_editor_scene3d_save(
    const HyrEditorSession *session,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_required);
HyrStatus hyr_editor_scene3d_load(
    HyrEditorSession *session,
    const uint8_t *encoded,
    size_t encoded_bytes);

#ifdef __cplusplus
}
#endif

#endif
