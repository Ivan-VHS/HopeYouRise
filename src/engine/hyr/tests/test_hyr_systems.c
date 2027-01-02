#include "hyr/hyr_animation.h"
#include "hyr/hyr_collision.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define Q16 INT32_C(65536)

static HyrMat4 translation(int32_t x, int32_t y, int32_t z)
{
    HyrMat4 matrix;
    hyr_mat4_identity(&matrix);
    matrix.m[3] = x;
    matrix.m[7] = y;
    matrix.m[11] = z;
    return matrix;
}

static void test_collision_contacts(void)
{
    const HyrAabb3 left = {
        {-Q16, -Q16, -Q16},
        {Q16, Q16, Q16}
    };
    const HyrAabb3 right = {
        {Q16 / 2, -Q16 / 2, -Q16 / 2},
        {2 * Q16, Q16 / 2, Q16 / 2}
    };
    const HyrAabb3 apart = {
        {3 * Q16, 0, 0},
        {4 * Q16, Q16, Q16}
    };
    HyrContact3 contact;
    int intersects = 0;

    assert(hyr_aabb3_validate(&left) == HYR_COLLISION_OK);
    assert(hyr_aabb3_intersects(&left, &right, &intersects) == HYR_COLLISION_OK);
    assert(intersects == 1);
    assert(hyr_aabb3_contact(&left, &right, &contact) == HYR_COLLISION_OK);
    assert(contact.axis == 0u);
    assert(contact.normal.x == Q16);
    assert(contact.penetration == Q16 / 2);

    assert(hyr_aabb3_intersects(&left, &apart, &intersects) == HYR_COLLISION_OK);
    assert(intersects == 0);
    assert(hyr_aabb3_contact(&left, &apart, &contact) == HYR_COLLISION_NO_CONTACT);

    {
        const HyrAabb3 invalid = {{2, 0, 0}, {1, 1, 1}};
        assert(hyr_aabb3_validate(&invalid) == HYR_COLLISION_INVALID);
    }
    {
        const HyrAabb3 huge_left = {{INT32_MIN, INT32_MIN, INT32_MIN}, {INT32_MAX, INT32_MAX, INT32_MAX}};
        const HyrAabb3 huge_right = {{INT32_MIN, INT32_MIN, INT32_MIN}, {INT32_MAX, INT32_MAX, INT32_MAX}};
        assert(hyr_aabb3_contact(&huge_left, &huge_right, &contact)
            == HYR_COLLISION_OVERFLOW);
    }
}

static void test_animation_clock(void)
{
    const uint32_t frames[] = {10u, 20u, 30u};
    const uint32_t events[] = {0u, 1u, 2u};
    const HyrAnimClip once = {
        frames, events, 3u, 1u, (uint8_t)HYR_ANIM_ONCE, 0u
    };
    HyrAnimPlayer player;
    HyrAnimEvent output[4];
    size_t count = 0u;

    assert(hyr_anim_clip_validate(&once) == HYR_ANIM_OK);
    assert(hyr_anim_player_init(&once, &player) == HYR_ANIM_OK);
    assert(hyr_anim_current_frame_id(&once, &player) == 10u);

    {
        const HyrAnimPlayer before = player;
        memset(output, 0x5a, sizeof(output));
        assert(hyr_anim_advance(&once, &player, 2u, output, 1u, &count)
            == HYR_ANIM_BUFFER_SMALL);
        assert(count == 2u);
        assert(memcmp(&before, &player, sizeof(before)) == 0);
        assert(output[0].frame_index == UINT32_C(0x5a5a5a5a));
    }

    assert(hyr_anim_advance(&once, &player, 2u, output, 4u, &count) == HYR_ANIM_OK);
    assert(count == 2u);
    assert(output[0].frame_index == 1u && output[0].event_mask == 1u);
    assert(output[1].frame_index == 2u && output[1].event_mask == 2u);
    assert(hyr_anim_current_frame_id(&once, &player) == 30u);
    assert(hyr_anim_advance(&once, &player, 1u, output, 4u, &count) == HYR_ANIM_FINISHED);
    assert(player.finished == 1u && player.frame_index == 2u);

    {
        const HyrAnimClip loop = {
            frames, events, 3u, 1u, (uint8_t)HYR_ANIM_LOOP, 0u
        };
        assert(hyr_anim_player_init(&loop, &player) == HYR_ANIM_OK);
        assert(hyr_anim_advance(&loop, &player, 3u, output, 4u, &count) == HYR_ANIM_OK);
        assert(player.frame_index == 0u);
        assert(count == 2u);
    }

    {
        const HyrAnimClip ping_pong = {
            frames, events, 3u, 1u, (uint8_t)HYR_ANIM_PING_PONG, 0u
        };
        assert(hyr_anim_player_init(&ping_pong, &player) == HYR_ANIM_OK);
        assert(hyr_anim_advance(&ping_pong, &player, 3u, output, 4u, &count) == HYR_ANIM_OK);
        assert(player.frame_index == 1u);
        assert(player.direction == -1);
        assert(count == 3u);
    }

    assert(hyr_anim_advance(&once, &player, HYR_ANIM_MAX_ADVANCE_TICKS + 1u,
        output, 4u, &count) == HYR_ANIM_INVALID);
}

int main(void)
{
    test_collision_contacts();
    test_animation_clock();
    puts("HYR collision and animation systems tests: PASS");
    return 0;
}
