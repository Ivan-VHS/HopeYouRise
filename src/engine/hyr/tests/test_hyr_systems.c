#include "hyr/hyr.h"
#include "hyr/hyr_animation.h"
#include "hyr/hyr_collision.h"
#include "hyr/hyr_scene.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define Q16 INT32_C(65536)

static void test_scene_save_load_and_editor_history(void)
{
    HyrWorld world;
    HyrWorld restored;
    HyrHandle entity;
    HyrHandle restored_entity;
    HyrSceneEditor editor;
    HyrTransform initial = {10 * Q16, 20 * Q16, Q16, Q16};
    HyrTransform moved = {42 * Q16, 24 * Q16, Q16, Q16};
    uint8_t encoded[HYR_SCENE_SAVE_BYTES];
    size_t required = 0u;

    assert(hyr_world_init(&world, UINT64_C(1001), 120u) == HYR_OK);
    assert(hyr_entity_create(&world, &entity) == HYR_OK);
    assert(hyr_transform_set(&world, entity, initial) == HYR_OK);

    assert(hyr_scene_save(&world, NULL, 0u, &required) == HYR_BUFFER_SMALL);
    assert(required == sizeof(encoded));
    assert(hyr_scene_save(&world, encoded, sizeof(encoded), &required) == HYR_OK);

    assert(hyr_world_init(&restored, UINT64_C(2002), 60u) == HYR_OK);
    assert(hyr_scene_load(&restored, encoded, required, UINT64_C(2002)) == HYR_OK);
    restored_entity.world_id = restored.world_id;
    restored_entity.index = entity.index;
    restored_entity.generation = entity.generation;
    assert(restored.entities[restored_entity.index].active == 1u);
    assert(restored.entities[restored_entity.index].transform.x == initial.x);
    assert(restored.entities[restored_entity.index].transform.y == initial.y);

    assert(hyr_scene_editor_init(&editor, &restored) == HYR_OK);
    assert(hyr_scene_editor_select(&editor, restored_entity) == HYR_OK);
    assert(hyr_scene_editor_transform(&editor, moved) == HYR_OK);
    assert(restored.entities[restored_entity.index].transform.x == moved.x);
    assert(hyr_scene_editor_undo(&editor) == HYR_OK);
    assert(restored.entities[restored_entity.index].transform.x == initial.x);
    assert(hyr_scene_editor_redo(&editor) == HYR_OK);
    assert(restored.entities[restored_entity.index].transform.x == moved.x);

    /* CRC failure must not partially replace the existing world. */
    {
        const HyrWorld before = restored;
        encoded[sizeof(encoded) - 1u] ^= 0x01u;
        assert(hyr_scene_load(&restored, encoded, required, UINT64_C(2002)) == HYR_INVALID);
        assert(memcmp(&before, &restored, sizeof(before)) == 0);
    }

    {
        HyrHandle stale = restored_entity;
        stale.generation++;
        assert(hyr_scene_editor_select(&editor, stale) == HYR_STALE);
    }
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
        const HyrAabb3 huge_left = {
            {INT32_MIN, INT32_MIN, INT32_MIN},
            {INT32_MAX, INT32_MAX, INT32_MAX}
        };
        const HyrAabb3 huge_right = huge_left;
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
    test_scene_save_load_and_editor_history();
    test_collision_contacts();
    test_animation_clock();
    puts("HYR scene persistence, editor, collision and animation tests: PASS");
    return 0;
}
