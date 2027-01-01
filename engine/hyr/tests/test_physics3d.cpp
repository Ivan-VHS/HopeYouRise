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

    /* Exercise LinearCast with a one-tick, high-speed thin-wall crossing. */
    HyrPhysics3DConfig ccd_config{};
    ccd_config.max_bodies = 8u;
    ccd_config.max_body_pairs = 64u;
    ccd_config.max_contact_constraints = 64u;
    HyrPhysics3D *ccd_world = hyr_physics3d_create(&ccd_config);
    assert(ccd_world != nullptr);

    HyrPhysics3DBodyDesc wall{};
    wall.shape = HYR_PHYSICS3D_SHAPE_BOX;
    wall.motion = HYR_PHYSICS3D_MOTION_STATIC;
    wall.half_extents[0] = 0.05f;
    wall.half_extents[1] = 5.0f;
    wall.half_extents[2] = 5.0f;
    wall.rotation_xyzw[3] = 1.0f;
    HyrPhysics3DBodyHandle wall_handle{};
    assert(hyr_physics3d_create_body(ccd_world, &wall, &wall_handle) == HYR_PHYSICS3D_OK);

    HyrPhysics3DBodyDesc fast_body{};
    fast_body.shape = HYR_PHYSICS3D_SHAPE_SPHERE;
    fast_body.motion = HYR_PHYSICS3D_MOTION_DYNAMIC;
    fast_body.position[0] = -2.0f;
    fast_body.rotation_xyzw[3] = 1.0f;
    fast_body.linear_velocity[0] = 300.0f;
    fast_body.radius = 0.25f;
    fast_body.continuous_collision = 1u;
    fast_body.allow_sleeping = 0u;
    HyrPhysics3DBodyHandle fast_handle{};
    assert(hyr_physics3d_create_body(ccd_world, &fast_body, &fast_handle) == HYR_PHYSICS3D_OK);
    assert(hyr_physics3d_step(ccd_world, 1.0f / 60.0f, 1u) == HYR_PHYSICS3D_OK);

    HyrPhysics3DBodyState fast_state{};
    assert(hyr_physics3d_get_body_state(ccd_world, fast_handle, &fast_state) == HYR_PHYSICS3D_OK);
    assert(std::isfinite(fast_state.position[0]));
    assert(fast_state.position[0] < 0.0f);
    assert(fast_state.position[0] > -1.0f);
    assert(hyr_physics3d_destroy_body(ccd_world, fast_handle) == HYR_PHYSICS3D_OK);
    assert(hyr_physics3d_destroy_body(ccd_world, wall_handle) == HYR_PHYSICS3D_OK);
    hyr_physics3d_destroy(ccd_world);
    std::puts("HYR Jolt 3D physics and high-speed CCD tests passed");
    return 0;
}
