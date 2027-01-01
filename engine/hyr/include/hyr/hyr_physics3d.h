#ifndef HYR_PHYSICS3D_H
#define HYR_PHYSICS3D_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_PHYSICS3D_MAX_HULL_POINTS 256u
#define HYR_PHYSICS3D_CONSTRAINT_CAPACITY 4096u
#define HYR_PHYSICS3D_SNAPSHOT_VERSION 1u
#define HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES 56u
#define HYR_PHYSICS3D_SNAPSHOT_MAX_BYTES (16u * 1024u * 1024u)

typedef struct HyrPhysics3D HyrPhysics3D;

typedef enum HyrPhysics3DStatus {
    HYR_PHYSICS3D_OK = 0,
    HYR_PHYSICS3D_INVALID,
    HYR_PHYSICS3D_CAPACITY,
    HYR_PHYSICS3D_NOT_FOUND,
    HYR_PHYSICS3D_BACKEND_ERROR,
    HYR_PHYSICS3D_BUFFER_SMALL,
    HYR_PHYSICS3D_CORRUPT,
    HYR_PHYSICS3D_STALE
} HyrPhysics3DStatus;

typedef enum HyrPhysics3DShape {
    HYR_PHYSICS3D_SHAPE_BOX = 1,
    HYR_PHYSICS3D_SHAPE_SPHERE = 2,
    HYR_PHYSICS3D_SHAPE_CAPSULE = 3,
    HYR_PHYSICS3D_SHAPE_CONVEX_HULL = 4
} HyrPhysics3DShape;

typedef enum HyrPhysics3DMotion {
    HYR_PHYSICS3D_MOTION_STATIC = 0,
    HYR_PHYSICS3D_MOTION_KINEMATIC = 1,
    HYR_PHYSICS3D_MOTION_DYNAMIC = 2
} HyrPhysics3DMotion;

typedef enum HyrPhysics3DConstraintKind {
    HYR_PHYSICS3D_CONSTRAINT_FIXED = 1,
    HYR_PHYSICS3D_CONSTRAINT_HINGE = 2
} HyrPhysics3DConstraintKind;

typedef struct HyrPhysics3DBodyHandle {
    uint32_t index;
    uint32_t generation;
} HyrPhysics3DBodyHandle;

typedef struct HyrPhysics3DConstraintHandle {
    uint32_t index;
    uint32_t generation;
} HyrPhysics3DConstraintHandle;

typedef struct HyrPhysics3DConfig {
    uint32_t max_bodies;
    uint32_t max_body_pairs;
    uint32_t max_contact_constraints;
    uint32_t worker_threads; /* 0 selects the backend default. */
    float gravity[3];
} HyrPhysics3DConfig;

typedef struct HyrPhysics3DBodyDesc {
    HyrPhysics3DShape shape;
    HyrPhysics3DMotion motion;
    float position[3];
    float rotation_xyzw[4];
    float linear_velocity[3];
    float angular_velocity[3];
    float half_extents[3]; /* Box half extents. */
    float radius;          /* Sphere/capsule radius. */
    float half_height;     /* Capsule cylinder half height, excluding caps. */
    const float *hull_points_xyz;
    uint32_t hull_point_count;
    float friction;
    float restitution;
    float linear_damping;
    float angular_damping;
    uint8_t continuous_collision; /* Enables linear-cast CCD for moving bodies. */
    uint8_t allow_sleeping;
} HyrPhysics3DBodyDesc;

typedef struct HyrPhysics3DBodyState {
    float position[3];
    float rotation_xyzw[4];
    float linear_velocity[3];
    float angular_velocity[3];
    uint8_t active;
} HyrPhysics3DBodyState;

typedef struct HyrPhysics3DRayHit {
    HyrPhysics3DBodyHandle body;
    float fraction;
    float point[3];
} HyrPhysics3DRayHit;

/* Create a Jolt-backed 3D rigid-body world. Mutation and stepping calls on one
 * world must be serialized by the caller. Independent worlds may run in
 * parallel. */
HyrPhysics3D *hyr_physics3d_create(const HyrPhysics3DConfig *config);
void hyr_physics3d_destroy(HyrPhysics3D *world);
HyrPhysics3DStatus hyr_physics3d_step(HyrPhysics3D *world, float delta_seconds, uint32_t collision_steps);

HyrPhysics3DStatus hyr_physics3d_create_body(
    HyrPhysics3D *world, const HyrPhysics3DBodyDesc *desc, HyrPhysics3DBodyHandle *out_handle);
HyrPhysics3DStatus hyr_physics3d_destroy_body(HyrPhysics3D *world, HyrPhysics3DBodyHandle body);
HyrPhysics3DStatus hyr_physics3d_get_body_state(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle body, HyrPhysics3DBodyState *out_state);
HyrPhysics3DStatus hyr_physics3d_set_transform(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle body,
    const float position[3], const float rotation_xyzw[4], int activate);
HyrPhysics3DStatus hyr_physics3d_set_velocity(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle body,
    const float linear_velocity[3], const float angular_velocity[3]);
HyrPhysics3DStatus hyr_physics3d_add_force(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle body, const float force[3]);
HyrPhysics3DStatus hyr_physics3d_add_impulse(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle body, const float impulse[3]);

HyrPhysics3DStatus hyr_physics3d_create_fixed_joint(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle body_a, HyrPhysics3DBodyHandle body_b,
    HyrPhysics3DConstraintHandle *out_handle);
HyrPhysics3DStatus hyr_physics3d_create_hinge_joint(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle body_a, HyrPhysics3DBodyHandle body_b,
    const float world_anchor[3], const float world_axis[3],
    float min_angle_radians, float max_angle_radians,
    HyrPhysics3DConstraintHandle *out_handle);
HyrPhysics3DStatus hyr_physics3d_destroy_joint(
    HyrPhysics3D *world, HyrPhysics3DConstraintHandle constraint);

HyrPhysics3DStatus hyr_physics3d_raycast(
    HyrPhysics3D *world, const float origin[3], const float direction[3],
    float max_distance, HyrPhysics3DRayHit *out_hit, int *out_hit_found);

/* Bounded live-world snapshots use Jolt 5.6.0 SaveState/RestoreState. A
 * snapshot is valid only for the same world topology (no body or joint
 * creation/destruction since capture). Callers must serialize all mutation,
 * step, save and restore operations on a world. The Jolt state blob is pinned
 * to the backend version recorded in the envelope; it is not a portable scene
 * format. output==NULL or insufficient capacity returns BUFFER_SMALL and
 * reports the exact required size. */
HyrPhysics3DStatus hyr_physics3d_state_save(
    HyrPhysics3D *world,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_required_bytes);
HyrPhysics3DStatus hyr_physics3d_state_restore(
    HyrPhysics3D *world,
    const uint8_t *snapshot,
    size_t snapshot_bytes);

#ifdef __cplusplus
}
#endif
#endif
