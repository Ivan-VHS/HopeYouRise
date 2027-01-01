#include "hyr/hyr.h"
#include "hyr/hyr_physics.h"

#include <assert.h>
#include <stdint.h>

#define Q16 INT32_C(65536)

int main(void)
{
    HyrWorld world;
    HyrHandle left;
    HyrHandle right;
    HyrPhysicsReport report;
    const HyrBody body = {Q16, Q16, 1u, 1u};
    const HyrRigidBody dynamic_body = {
        HYR_RIGID_BODY_DYNAMIC, Q16, 0, Q16 / 8
    };
    const HyrRigidBody static_body = {
        HYR_RIGID_BODY_STATIC, 0, 0, Q16 / 8
    };

    assert(hyr_world_init(&world, 7001u, 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &left) == HYR_OK);
    assert(hyr_entity_create(&world, &right) == HYR_OK);

    assert(hyr_transform_set(&world, left,
        (HyrTransform){0, 0, Q16, Q16}) == HYR_OK);
    assert(hyr_transform_set(&world, right,
        (HyrTransform){Q16, 0, Q16, Q16}) == HYR_OK);
    assert(hyr_velocity_set(&world, left, Q16, 0) == HYR_OK);
    assert(hyr_velocity_set(&world, right, 0, 0) == HYR_OK);
    assert(hyr_body_set(&world, left, body) == HYR_OK);
    assert(hyr_body_set(&world, right, body) == HYR_OK);
    assert(hyr_rigidbody_set(&world, left, dynamic_body) == HYR_OK);
    assert(hyr_rigidbody_set(&world, right, static_body) == HYR_OK);

    assert(hyr_physics_solve(&world, 4u, Q16 / 100, Q16 / 2, &report) == HYR_OK);
    assert(report.candidate_pairs == 1u);
    assert(report.resolved_contacts == 1u);
    assert(report.maximum_penetration_q16 > 0);
    assert(world.entities[left.index].velocity.x_per_sec <= Q16);

    assert(hyr_entity_destroy(&world, right) == HYR_OK);
    assert(hyr_physics_solve(&world, 4u, 0, Q16 / 2, &report) == HYR_OK);
    assert(report.candidate_pairs == 0u);
    return 0;
}
