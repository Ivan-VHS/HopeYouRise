#include "hyr/hyr_physics3d.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

int main() {
    HyrPhysics3DConfig config{};
    config.max_bodies = 64u;
    config.max_body_pairs = 1024u;
    config.max_contact_constraints = 512u;
    config.gravity[1] = -9.81f;
    HyrPhysics3D *world = hyr_physics3d_create(&config);
    assert(world != nullptr);

    HyrPhysics3DBodyDesc floor{};
    floor.shape = HYR_PHYSICS3D_SHAPE_BOX;
    floor.motion = HYR_PHYSICS3D_MOTION_STATIC;
    floor.position[1] = -0.5f;
    floor.half_extents[0] = 20.0f;
    floor.half_extents[1] = 0.5f;
    floor.half_extents[2] = 20.0f;
    floor.rotation_xyzw[3] = 1.0f;
    floor.friction = 0.8f;
    HyrPhysics3DBodyHandle floor_handle{};
    assert(hyr_physics3d_create_body(world, &floor, &floor_handle) == HYR_PHYSICS3D_OK);

    HyrPhysics3DBodyDesc body{};
    body.shape = HYR_PHYSICS3D_SHAPE_CONVEX_HULL;
    body.motion = HYR_PHYSICS3D_MOTION_DYNAMIC;
    body.position[1] = 4.0f;
    body.rotation_xyzw[3] = 1.0f;
    body.hull_point_count = 8u;
    const float hull[] = {
        -0.5f,-0.5f,-0.5f,  0.5f,-0.5f,-0.5f,
        0.5f,0.5f,-0.5f,   -0.5f,0.5f,-0.5f,
        -0.5f,-0.5f,0.5f,   0.5f,-0.5f,0.5f,
        0.5f,0.5f,0.5f,    -0.5f,0.5f,0.5f
    };
    body.hull_points_xyz = hull;
    body.friction = 0.5f;
    body.restitution = 0.05f;
    body.linear_damping = 0.02f;
    body.angular_damping = 0.04f;
    body.continuous_collision = 1u;
    body.allow_sleeping = 1u;
    HyrPhysics3DBodyHandle body_handle{};
    assert(hyr_physics3d_create_body(world, &body, &body_handle) == HYR_PHYSICS3D_OK);

    for (unsigned step = 0; step < 240u; ++step)
        assert(hyr_physics3d_step(world, 1.0f / 60.0f, 2u) == HYR_PHYSICS3D_OK);

    HyrPhysics3DBodyState state{};
    assert(hyr_physics3d_get_body_state(world, body_handle, &state) == HYR_PHYSICS3D_OK);
    assert(std::isfinite(state.position[1]));
    assert(state.position[1] > 0.2f && state.position[1] < 2.0f);

    const float ray_origin[] = {0.0f, 5.0f, 0.0f};
    const float ray_direction[] = {0.0f, -1.0f, 0.0f};
    HyrPhysics3DRayHit hit{};
    int found = 0;
    assert(hyr_physics3d_raycast(world, ray_origin, ray_direction, 10.0f, &hit, &found) == HYR_PHYSICS3D_OK);
    assert(found == 1);

    size_t snapshot_bytes = 0u;
    assert(hyr_physics3d_state_save(world, nullptr, 0u, &snapshot_bytes) ==
        HYR_PHYSICS3D_BUFFER_SMALL);
    assert(snapshot_bytes > HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES);
    std::vector<uint8_t> snapshot(snapshot_bytes);
    assert(hyr_physics3d_state_save(world, snapshot.data(), snapshot.size(),
        &snapshot_bytes) == HYR_PHYSICS3D_OK);

    /* A snapshot cannot be replayed into a different world that merely has
     * the same body capacity, shape order and entity counts. */
    HyrPhysics3D *other_world = hyr_physics3d_create(&config);
    assert(other_world != nullptr);
    HyrPhysics3DBodyHandle other_floor_handle{};
    HyrPhysics3DBodyHandle other_body_handle{};
    assert(hyr_physics3d_create_body(other_world, &floor, &other_floor_handle) ==
        HYR_PHYSICS3D_OK);
    assert(hyr_physics3d_create_body(other_world, &body, &other_body_handle) ==
        HYR_PHYSICS3D_OK);
    assert(hyr_physics3d_state_restore(other_world, snapshot.data(), snapshot.size()) ==
        HYR_PHYSICS3D_STALE);
    hyr_physics3d_destroy(other_world);

    const HyrPhysics3DBodyState before_restore = state;
    const float movement_velocity[] = {3.0f, 0.0f, 0.0f};
    const float zero_velocity[] = {0.0f, 0.0f, 0.0f};
    assert(hyr_physics3d_set_velocity(world, body_handle,
        movement_velocity, zero_velocity) == HYR_PHYSICS3D_OK);
    for (unsigned step = 0u; step < 6u; ++step) {
        assert(hyr_physics3d_step(world, 1.0f / 60.0f, 2u) == HYR_PHYSICS3D_OK);
    }
    assert(hyr_physics3d_get_body_state(world, body_handle, &state) == HYR_PHYSICS3D_OK);
    assert(std::fabs(state.position[0] - before_restore.position[0]) > 0.01f);

    assert(hyr_physics3d_state_restore(world, snapshot.data(), snapshot.size()) ==
        HYR_PHYSICS3D_OK);
    HyrPhysics3DBodyState restored{};
    assert(hyr_physics3d_get_body_state(world, body_handle, &restored) == HYR_PHYSICS3D_OK);
    for (unsigned axis = 0u; axis < 3u; ++axis) {
        assert(std::fabs(restored.position[axis] - before_restore.position[axis]) < 1.0e-4f);
        assert(std::fabs(restored.linear_velocity[axis] -
            before_restore.linear_velocity[axis]) < 1.0e-4f);
        assert(std::fabs(restored.angular_velocity[axis] -
            before_restore.angular_velocity[axis]) < 1.0e-4f);
    }

    std::vector<uint8_t> corrupted = snapshot;
    corrupted.back() ^= 0x40u;
    assert(hyr_physics3d_state_restore(world, corrupted.data(), corrupted.size()) ==
        HYR_PHYSICS3D_CORRUPT);
    assert(hyr_physics3d_get_body_state(world, body_handle, &state) == HYR_PHYSICS3D_OK);
    for (unsigned axis = 0u; axis < 3u; ++axis) {
        assert(std::fabs(state.position[axis] - before_restore.position[axis]) < 1.0e-4f);
    }

    HyrPhysics3DBodyDesc extra{};
    extra.shape = HYR_PHYSICS3D_SHAPE_SPHERE;
    extra.motion = HYR_PHYSICS3D_MOTION_DYNAMIC;
    extra.position[0] = 5.0f;
    extra.rotation_xyzw[3] = 1.0f;
    extra.radius = 0.25f;
    extra.friction = 0.5f;
    HyrPhysics3DBodyHandle extra_handle{};
    assert(hyr_physics3d_create_body(world, &extra, &extra_handle) == HYR_PHYSICS3D_OK);
    assert(hyr_physics3d_state_restore(world, snapshot.data(), snapshot.size()) ==
        HYR_PHYSICS3D_STALE);
    assert(hyr_physics3d_destroy_body(world, extra_handle) == HYR_PHYSICS3D_OK);

    assert(hyr_physics3d_destroy_body(world, body_handle) == HYR_PHYSICS3D_OK);
    assert(hyr_physics3d_get_body_state(world, body_handle, &state) == HYR_PHYSICS3D_NOT_FOUND);
    hyr_physics3d_destroy(world);
    std::puts("HYR Jolt 3D physics tests passed");
    return 0;
}
