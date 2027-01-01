#ifndef HYR_SCENE3D_H
#define HYR_SCENE3D_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_SCENE3D_VERSION 1u
#define HYR_SCENE3D_MAX_ENTITIES 256u
#define HYR_SCENE3D_MAX_MATERIALS 128u
#define HYR_SCENE3D_HEADER_BYTES 32u
#define HYR_SCENE3D_MATERIAL_BYTES 76u
#define HYR_SCENE3D_ENTITY_BYTES 188u
#define HYR_SCENE3D_TRAILER_BYTES 4u
#define HYR_SCENE3D_MAX_BYTES (HYR_SCENE3D_HEADER_BYTES + \
    HYR_SCENE3D_MAX_MATERIALS * HYR_SCENE3D_MATERIAL_BYTES + \
    HYR_SCENE3D_MAX_ENTITIES * HYR_SCENE3D_ENTITY_BYTES + \
    HYR_SCENE3D_TRAILER_BYTES)

typedef enum HyrScene3DStatus {
    HYR_SCENE3D_OK = 0,
    HYR_SCENE3D_INVALID,
    HYR_SCENE3D_BUFFER_SMALL,
    HYR_SCENE3D_CORRUPT,
    HYR_SCENE3D_UNSUPPORTED_VERSION,
    HYR_SCENE3D_CAPACITY
} HyrScene3DStatus;

typedef enum HyrScene3DComponent {
    HYR_SCENE3D_COMPONENT_MESH = 1u << 0,
    HYR_SCENE3D_COMPONENT_CAMERA = 1u << 1,
    HYR_SCENE3D_COMPONENT_LIGHT = 1u << 2,
    HYR_SCENE3D_COMPONENT_RIGID_BODY = 1u << 3
} HyrScene3DComponent;

typedef enum HyrScene3DLightType {
    HYR_SCENE3D_LIGHT_DIRECTIONAL = 1,
    HYR_SCENE3D_LIGHT_POINT = 2,
    HYR_SCENE3D_LIGHT_SPOT = 3
} HyrScene3DLightType;

typedef enum HyrScene3DShape {
    HYR_SCENE3D_SHAPE_BOX = 1,
    HYR_SCENE3D_SHAPE_SPHERE = 2,
    HYR_SCENE3D_SHAPE_CAPSULE = 3
} HyrScene3DShape;

typedef enum HyrScene3DMotion {
    HYR_SCENE3D_MOTION_STATIC = 0,
    HYR_SCENE3D_MOTION_KINEMATIC = 1,
    HYR_SCENE3D_MOTION_DYNAMIC = 2
} HyrScene3DMotion;

typedef struct HyrScene3DMaterial {
    float base_color_rgba[4];
    float emissive_rgb[3];
    float metallic;
    float roughness;
    float normal_scale;
    uint64_t base_color_texture;
    uint64_t normal_texture;
    uint64_t metallic_roughness_texture;
    uint64_t emissive_texture;
    uint32_t flags;
} HyrScene3DMaterial;

typedef struct HyrScene3DTransform {
    float position[3];
    float rotation_xyzw[4];
    float scale[3];
} HyrScene3DTransform;

typedef struct HyrScene3DMeshComponent {
    uint64_t mesh_asset;
    uint32_t material_index;
    uint32_t flags;
} HyrScene3DMeshComponent;

typedef struct HyrScene3DCameraComponent {
    float vertical_fov_radians;
    float near_plane;
    float far_plane;
    float exposure;
    uint32_t flags;
} HyrScene3DCameraComponent;

typedef struct HyrScene3DLightComponent {
    HyrScene3DLightType type;
    float color_rgb[3];
    float intensity;
    float range;
    float inner_cone_radians;
    float outer_cone_radians;
} HyrScene3DLightComponent;

typedef struct HyrScene3DRigidBodyComponent {
    HyrScene3DShape shape;
    HyrScene3DMotion motion;
    float half_extents[3];
    float radius;
    float half_height;
    float mass;
    float friction;
    float restitution;
    float linear_damping;
    float angular_damping;
    uint32_t flags;
} HyrScene3DRigidBodyComponent;

typedef struct HyrScene3DEntity {
    uint64_t id;
    uint64_t parent_id;
    uint32_t generation;
    uint32_t flags;
    uint32_t component_mask;
    HyrScene3DTransform transform;
    HyrScene3DMeshComponent mesh;
    HyrScene3DCameraComponent camera;
    HyrScene3DLightComponent light;
    HyrScene3DRigidBodyComponent rigid_body;
} HyrScene3DEntity;

typedef struct HyrScene3DDocument {
    uint64_t scene_id;
    uint32_t tick_hz;
    uint32_t entity_count;
    uint32_t material_count;
    HyrScene3DMaterial materials[HYR_SCENE3D_MAX_MATERIALS];
    HyrScene3DEntity entities[HYR_SCENE3D_MAX_ENTITIES];
} HyrScene3DDocument;

void hyr_scene3d_init(HyrScene3DDocument *document, uint64_t scene_id, uint32_t tick_hz);
HyrScene3DStatus hyr_scene3d_validate(const HyrScene3DDocument *document);
HyrScene3DStatus hyr_scene3d_encoded_size(
    const HyrScene3DDocument *document, size_t *required_bytes);
HyrScene3DStatus hyr_scene3d_encode(
    const HyrScene3DDocument *document,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes);
HyrScene3DStatus hyr_scene3d_decode(
    HyrScene3DDocument *document,
    const uint8_t *encoded,
    size_t encoded_bytes);

#ifdef __cplusplus
}
#endif
#endif
