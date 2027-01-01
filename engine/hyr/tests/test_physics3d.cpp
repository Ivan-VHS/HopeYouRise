#include "hyr/hyr_physics3d.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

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

    assert(hyr_physics3d_destroy_body(world, body_handle) == HYR_PHYSICS3D_OK);
    assert(hyr_physics3d_get_body_state(world, body_handle, &state) == HYR_PHYSICS3D_NOT_FOUND);
    hyr_physics3d_destroy(world);
    std::puts("HYR Jolt 3D physics tests passed");
    return 0;
}
