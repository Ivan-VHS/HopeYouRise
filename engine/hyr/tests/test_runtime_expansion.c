#include "hyr/hyr_ai.h"
#include "hyr/hyr_broadphase.h"
#include "hyr/hyr_camera_rig.h"
#include "hyr/hyr_combat.h"
#include "hyr/hyr_event_bus.h"
#include "hyr/hyr_input.h"
#include "hyr/hyr_navgrid.h"
#include "hyr/hyr_particles.h"
#include "hyr/hyr_system_graph.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static const uint32_t Q16 = UINT32_C(65536);

static void submit_input(
    HyrInputSystem *input, uint64_t tick, uint64_t sequence,
    HyrInputEventKind kind, uint32_t control, int32_t value) {
    const HyrInputEvent event = {
        tick, sequence, 0u, 1u, control, value, (uint8_t)kind, {0u, 0u, 0u}
    };
    assert(hyr_input_submit(input, event) == HYR_INPUT_OK);
}

static void test_input_motion_and_focus(void) {
    HyrInputSystem input;
    HyrInputFrame frame;
    assert(hyr_input_init(&input, HYR_SOCD_NEUTRAL) == HYR_INPUT_OK);
    assert(hyr_input_device_connect(&input, 0u, 1u) == HYR_INPUT_OK);
    for (uint32_t control = 0u; control < 4u; ++control) {
        assert(hyr_input_bind(&input, (HyrInputBinding){
            0u, control, (uint8_t)control, HYR_INPUT_BIND_BUTTON, 0u
        }) == HYR_INPUT_OK);
    }
    submit_input(&input, 0u, 1u, HYR_INPUT_EVENT_BUTTON, 2u, 1);
    assert(hyr_input_consume_tick(&input, 0u, &frame) == HYR_INPUT_OK);
    assert(frame.directions == HYR_DIR_DOWN);
    submit_input(&input, 1u, 2u, HYR_INPUT_EVENT_BUTTON, 1u, 1);
    assert(hyr_input_consume_tick(&input, 1u, &frame) == HYR_INPUT_OK);
    assert(frame.directions == HYR_DIR_DOWN_FORWARD);
    submit_input(&input, 2u, 3u, HYR_INPUT_EVENT_BUTTON, 2u, 0);
    assert(hyr_input_consume_tick(&input, 2u, &frame) == HYR_INPUT_OK);
    assert(frame.directions == HYR_DIR_FORWARD);
    assert(hyr_input_motion_matches(&input, HYR_MOTION_QCF, 1, 2u, 0u) == 1);

    submit_input(&input, 3u, 4u, HYR_INPUT_EVENT_FOCUS_LOST, 0u, 0);
    assert(hyr_input_consume_tick(&input, 3u, &frame) == HYR_INPUT_OK);
    assert(frame.buttons == 0u);
    assert(frame.released == (UINT32_C(1) << 1u));
    assert(hyr_input_consume_tick(&input, 3u, &frame) == HYR_INPUT_ORDER);
    assert(hyr_input_submit(&input, (HyrInputEvent){
        3u, 5u, 0u, 1u, 2u, 1, HYR_INPUT_EVENT_BUTTON, {0u, 0u, 0u}
    }) == HYR_INPUT_ORDER);
    assert(hyr_input_submit(&input, (HyrInputEvent){
        4u, 5u, 0u, 99u, 2u, 1, HYR_INPUT_EVENT_BUTTON, {0u, 0u, 0u}
    }) == HYR_INPUT_STALE);
    assert(hyr_input_device_disconnect(&input, 0u, 1u) == HYR_INPUT_OK);
    assert(hyr_input_device_connect(&input, 0u, 2u) == HYR_INPUT_OK);

    HyrInputSystem charge;
    assert(hyr_input_init(&charge, HYR_SOCD_NEUTRAL) == HYR_INPUT_OK);
    assert(hyr_input_device_connect(&charge, 0u, 1u) == HYR_INPUT_OK);
    assert(hyr_input_bind(&charge, (HyrInputBinding){0u, 0u, 0u, HYR_INPUT_BIND_BUTTON, 0u}) == HYR_INPUT_OK);
    assert(hyr_input_bind(&charge, (HyrInputBinding){0u, 1u, 1u, HYR_INPUT_BIND_BUTTON, 0u}) == HYR_INPUT_OK);
    submit_input(&charge, 0u, 1u, HYR_INPUT_EVENT_BUTTON, 0u, 1);
    assert(hyr_input_consume_tick(&charge, 0u, &frame) == HYR_INPUT_OK);
    for (uint64_t tick = 1u; tick <= 4u; ++tick) {
        assert(hyr_input_consume_tick(&charge, tick, &frame) == HYR_INPUT_OK);
    }
    submit_input(&charge, 5u, 2u, HYR_INPUT_EVENT_BUTTON, 0u, 0);
    submit_input(&charge, 5u, 3u, HYR_INPUT_EVENT_BUTTON, 1u, 1);
    assert(hyr_input_consume_tick(&charge, 5u, &frame) == HYR_INPUT_OK);
    assert(hyr_input_motion_matches(&charge, HYR_MOTION_CHARGE_FORWARD, 1, 2u, 4u) == 1);

    HyrInputSystem socd;
    assert(hyr_input_init(&socd, HYR_SOCD_NEUTRAL) == HYR_INPUT_OK);
    assert(hyr_input_device_connect(&socd, 0u, 1u) == HYR_INPUT_OK);
    assert(hyr_input_bind(&socd, (HyrInputBinding){0u, 0u, 0u, HYR_INPUT_BIND_BUTTON, 0u}) == HYR_INPUT_OK);
    assert(hyr_input_bind(&socd, (HyrInputBinding){0u, 1u, 1u, HYR_INPUT_BIND_BUTTON, 0u}) == HYR_INPUT_OK);
    submit_input(&socd, 0u, 1u, HYR_INPUT_EVENT_BUTTON, 0u, 1);
    submit_input(&socd, 0u, 2u, HYR_INPUT_EVENT_BUTTON, 1u, 1);
    assert(hyr_input_consume_tick(&socd, 0u, &frame) == HYR_INPUT_OK);
    assert(frame.directions == 0u);
    assert(hyr_input_consume_tick(&socd, 0u, &frame) == HYR_INPUT_ORDER);

    HyrInputSystem last_input;
    assert(hyr_input_init(&last_input, HYR_SOCD_LAST_INPUT) == HYR_INPUT_OK);
    assert(hyr_input_device_connect(&last_input, 0u, 1u) == HYR_INPUT_OK);
    assert(hyr_input_bind(&last_input, (HyrInputBinding){0u, 0u, 0u, HYR_INPUT_BIND_BUTTON, 0u}) == HYR_INPUT_OK);
    assert(hyr_input_bind(&last_input, (HyrInputBinding){0u, 1u, 1u, HYR_INPUT_BIND_BUTTON, 0u}) == HYR_INPUT_OK);
    submit_input(&last_input, 0u, 1u, HYR_INPUT_EVENT_BUTTON, 0u, 1);
    assert(hyr_input_consume_tick(&last_input, 0u, &frame) == HYR_INPUT_OK);
    assert(frame.directions == HYR_DIR_BACK);
    submit_input(&last_input, 1u, 2u, HYR_INPUT_EVENT_BUTTON, 1u, 1);
    assert(hyr_input_consume_tick(&last_input, 1u, &frame) == HYR_INPUT_OK);
    assert(frame.directions == HYR_DIR_FORWARD);
}

static HyrMoveDef make_test_move(uint32_t id, uint32_t command, uint32_t flags) {
    HyrMoveDef move = {0};
    move.move_id = id;
    move.command_mask = command;
    move.class_mask = 1u;
    move.cancel_mask = 1u;
    move.total_frames = 4u;
    move.startup_frames = 1u;
    move.active_first = 1u;
    move.active_end = 2u;
    move.recovery_end = 4u;
    move.hitstun_frames = 3u;
    move.blockstun_frames = 2u;
    move.hitstop_frames = 1u;
    move.priority = 3u;
    move.damage = 10u;
    move.pushback_q16 = (int32_t)(Q16 / 8u);
    move.flags = (uint8_t)flags;
    move.hitbox_count = 1u;
    move.hitboxes[0] = (HyrCombatHitbox){
        (int32_t)(Q16 + Q16 / 4u), 0,
        (int32_t)(Q16 / 2u), (int32_t)(Q16 / 2u),
        1u, 2u, 0u, {0u, 0u, 0u}
    };
    return move;
}

static void setup_fight(HyrCombatWorld *world, int two_attacks, int guarding) {
    assert(hyr_combat_init(world, 0u) == HYR_COMBAT_OK);
    assert(hyr_combat_register_move(world,
        make_test_move(10u, UINT32_C(1) << 4u, HYR_MOVE_CLASHABLE)) == HYR_COMBAT_OK);
    assert(hyr_combat_add_fighter(world, 1u, 1u, 0, 0, 1, 100u, (int32_t)(Q16 / 2u)) == HYR_COMBAT_OK);
    assert(hyr_combat_add_fighter(world, 2u, 2u, (int32_t)(Q16 * 2u), 0,
        0, 100u, (int32_t)(Q16 / 2u)) == HYR_COMBAT_OK);
    if (guarding != 0) assert(hyr_combat_set_guarding(world, 2u, 1) == HYR_COMBAT_OK);
    (void)two_attacks;
}

static void test_combat_hit_block_clash_and_pushboxes(void) {
    HyrCombatWorld fight;
    HyrCombatEvent events[HYR_COMBAT_MAX_EVENTS];
    HyrInputFrame inputs[2] = {{0}};
    size_t required = 0u;
    HyrFighter defender;
    HyrFighter attacker;
    const uint32_t attack_bit = UINT32_C(1) << 4u;
    const uint32_t guard_bit = UINT32_C(1) << 0u;

    setup_fight(&fight, 0, 0);
    inputs[0].pressed = attack_bit;
    inputs[0].buttons = attack_bit;
    assert(hyr_combat_tick(&fight, inputs, 2u, NULL, 0u, &required) == HYR_COMBAT_BUFFER_SMALL);
    assert(required == 1u && fight.tick == 0u);
    assert(hyr_combat_tick(&fight, inputs, 2u, events, HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(required == 1u && events[0].kind == HYR_COMBAT_EVENT_MOVE_START);
    assert(hyr_combat_tick(&fight, inputs, 2u, events, HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 2u, &defender) == HYR_COMBAT_OK);
    assert(defender.health == 90u);
    assert(defender.hitstun_remaining == 3u);
    assert(defender.hitstop_remaining == 1u);
    int hit_found = 0;
    for (size_t i = 0u; i < required; ++i) if (events[i].kind == HYR_COMBAT_EVENT_HIT) hit_found = 1;
    assert(hit_found == 1);
    assert(hyr_combat_tick(&fight, inputs, 2u, events,
        HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 2u, &defender) == HYR_COMBAT_OK);
    assert(defender.hitstop_remaining == 0u);
    assert(defender.hitstun_remaining == 3u);
    assert(hyr_combat_tick(&fight, inputs, 2u, events,
        HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 2u, &defender) == HYR_COMBAT_OK);
    assert(defender.hitstun_remaining == 2u);

    setup_fight(&fight, 0, 1);
    inputs[0].pressed = attack_bit;
    inputs[0].buttons = attack_bit;
    inputs[1].pressed = 0u;
    inputs[1].buttons = guard_bit;
    assert(hyr_combat_tick(&fight, inputs, 2u, events, HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_tick(&fight, inputs, 2u, events, HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 2u, &defender) == HYR_COMBAT_OK);
    assert(defender.health == 100u);
    assert(defender.blockstun_remaining == 2u);
    int block_found = 0;
    for (size_t i = 0u; i < required; ++i) if (events[i].kind == HYR_COMBAT_EVENT_BLOCK) block_found = 1;
    assert(block_found == 1);

    setup_fight(&fight, 1, 0);
    inputs[0].pressed = attack_bit;
    inputs[0].buttons = attack_bit;
    inputs[1].pressed = attack_bit;
    inputs[1].buttons = attack_bit;
    assert(hyr_combat_tick(&fight, inputs, 2u, events, HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_tick(&fight, inputs, 2u, events, HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 1u, &attacker) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 2u, &defender) == HYR_COMBAT_OK);
    assert(attacker.health == 100u && defender.health == 100u);
    int clash_found = 0;
    for (size_t i = 0u; i < required; ++i) if (events[i].kind == HYR_COMBAT_EVENT_CLASH) clash_found = 1;
    assert(clash_found == 1);

    assert(hyr_combat_init(&fight, 0u) == HYR_COMBAT_OK);
    assert(hyr_combat_add_fighter(&fight, 1u, 1u, 0, 0, 1, 100u, (int32_t)(Q16 / 2u)) == HYR_COMBAT_OK);
    assert(hyr_combat_add_fighter(&fight, 2u, 2u, 0, 0, 0, 100u, (int32_t)(Q16 / 2u)) == HYR_COMBAT_OK);
    assert(hyr_combat_tick(&fight, NULL, 0u, events, HYR_COMBAT_MAX_EVENTS, &required) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 1u, &attacker) == HYR_COMBAT_OK);
    assert(hyr_combat_get_fighter(&fight, 2u, &defender) == HYR_COMBAT_OK);
    assert(attacker.x_q16 < defender.x_q16);
}

static HyrAIAction make_ai_action(uint32_t id, uint32_t command, HyrAICurve curve, uint16_t priority) {
    HyrAIAction action = {0};
    action.action_id = id;
    action.command_mask = command;
    action.cooldown_ticks = 5u;
    action.min_score = 1u;
    action.priority = (uint8_t)priority;
    action.term_count = 1u;
    action.terms[0] = (HyrAIFeatureTerm){
        0u, (uint8_t)curve, 0u, 655360, 0u, UINT16_MAX
    };
    return action;
}

static void test_ai_utility_selection(void) {
    HyrAIPlanner planner;
    HyrAIContext context;
    uint32_t action_id = 0u, command_mask = 0u;
    assert(hyr_ai_init(&planner) == HYR_AI_OK);
    assert(hyr_ai_register_action(&planner,
        make_ai_action(10u, 1u, HYR_AI_CURVE_LINEAR, 2u)) == HYR_AI_OK);
    assert(hyr_ai_register_action(&planner,
        make_ai_action(20u, 2u, HYR_AI_CURVE_INVERT, 1u)) == HYR_AI_OK);
    assert(hyr_ai_context_init(&context, 123u) == HYR_AI_OK);
    context.tick = 10u;
    assert(hyr_ai_set_feature(&context, 0u, 50000u) == HYR_AI_OK);
    assert(hyr_ai_choose(&planner, &context, &action_id, &command_mask) == HYR_AI_OK);
    assert(action_id == 10u && command_mask == 1u);
    assert(hyr_ai_record_action(&context, action_id, 10u) == HYR_AI_OK);
    assert(hyr_ai_choose(&planner, &context, &action_id, &command_mask) == HYR_AI_OK);
    assert(action_id == 20u && command_mask == 2u);

    HyrAIPlanner tied;
    HyrAIContext left, right;
    assert(hyr_ai_init(&tied) == HYR_AI_OK);
    assert(hyr_ai_register_action(&tied, make_ai_action(1u, 4u, HYR_AI_CURVE_LINEAR, 3u)) == HYR_AI_OK);
    assert(hyr_ai_register_action(&tied, make_ai_action(2u, 8u, HYR_AI_CURVE_LINEAR, 3u)) == HYR_AI_OK);
    assert(hyr_ai_context_init(&left, 987u) == HYR_AI_OK);
    assert(hyr_ai_context_init(&right, 987u) == HYR_AI_OK);
    assert(hyr_ai_set_feature(&left, 0u, 32768u) == HYR_AI_OK);
    assert(hyr_ai_set_feature(&right, 0u, 32768u) == HYR_AI_OK);
    uint32_t left_action = 0u, left_command = 0u, right_action = 0u, right_command = 0u;
    assert(hyr_ai_choose(&tied, &left, &left_action, &left_command) == HYR_AI_OK);
    assert(hyr_ai_choose(&tied, &right, &right_action, &right_command) == HYR_AI_OK);
    assert(left_action == right_action && left_command == right_command);
}

static HyrParticleConfig make_particle_config(void) {
    return (HyrParticleConfig){
        0, 0, 0, 0,
        (int32_t)Q16, (int32_t)Q16,
        0, 0,
        0, -(int32_t)Q16,
        (int32_t)Q16, (int32_t)Q16,
        2u, 2u,
        UINT32_C(0xffff8040), 3, 0u
    };
}

static void test_particles_and_camera(void) {
    HyrParticleSystem particles;
    HyrParticleDraw draws[8];
    size_t required = 0u;
    assert(hyr_particles_init(&particles, 60u, 7u) == HYR_PARTICLE_OK);
    const HyrParticleConfig config = make_particle_config();
    assert(hyr_particles_emit(&particles, &config, 4u) == HYR_PARTICLE_OK);
    assert(hyr_particles_build_draw_list(&particles, draws, 8u, &required) == HYR_PARTICLE_OK);
    assert(required == 4u);
    assert(draws[0].layer == 3);
    assert(hyr_particles_step(&particles, 1u) == HYR_PARTICLE_OK);
    assert(particles.active_count == 4u);
    assert(hyr_particles_step(&particles, 1u) == HYR_PARTICLE_OK);
    assert(particles.active_count == 0u);

    HyrParticleSystem overflow;
    assert(hyr_particles_init(&overflow, 1u, 9u) == HYR_PARTICLE_OK);
    overflow.active_count = 1u;
    overflow.particles[0] = (HyrParticle){
        INT32_MAX, 0, INT32_MAX, 0, 0, 0, (int32_t)Q16,
        1u, 0u, 4u, UINT32_MAX, 0, 1u, 0u
    };
    assert(hyr_particles_step(&overflow, 1u) == HYR_PARTICLE_OVERFLOW);
    assert(overflow.tick == 0u && overflow.particles[0].x_q16 == INT32_MAX);

    HyrCameraRig rig;
    HyrCameraOutput camera;
    assert(hyr_camera_rig_init(&rig, (int32_t)(10u * Q16), (int32_t)(10u * Q16), (int32_t)Q16) == HYR_CAMERA_OK);
    assert(hyr_camera_rig_set_limits(&rig, (int32_t)(Q16 / 2u), (int32_t)(Q16 * 4u),
        (int32_t)(Q16 / 2u)) == HYR_CAMERA_OK);
    assert(hyr_camera_rig_set_smoothing(&rig, 65536u) == HYR_CAMERA_OK);
    assert(hyr_camera_rig_set_bounds(&rig, (HyrCameraBounds){
        -(int32_t)(10u * Q16), -(int32_t)(10u * Q16),
        (int32_t)(10u * Q16), (int32_t)(10u * Q16)
    }) == HYR_CAMERA_OK);
    const HyrCameraTarget targets[2] = {
        {1u, -(int32_t)(2u * Q16), 0, 1u, {0u, 0u, 0u}},
        {2u, (int32_t)(2u * Q16), 0, 1u, {0u, 0u, 0u}}
    };
    assert(hyr_camera_rig_step(&rig, targets, 2u, 1u, &camera) == HYR_CAMERA_OK);
    assert(camera.x_q16 == 0);
    assert(camera.zoom_q16 >= (int32_t)Q16);
    assert(hyr_camera_rig_shake(&rig, (int32_t)(2u * Q16), 3u, 123u) == HYR_CAMERA_OK);
    assert(hyr_camera_rig_step(&rig, targets, 2u, 1u, &camera) == HYR_CAMERA_OK);
    assert(rig.shake_remaining_ticks == 2u);
    assert(hyr_camera_rig_step(&rig, targets, 2u, 2u, &camera) == HYR_CAMERA_OK);
    assert(rig.shake_remaining_ticks == 0u);
    assert(camera.shake_x_q16 == 0 && camera.shake_y_q16 == 0);
}

static void test_broadphase_pairs_and_queries(void) {
    HyrBroadphaseWorld world;
    HyrBroadphasePair pairs[8];
    uint32_t ids[8];
    size_t required_pairs = 0u;
    size_t required_ids = 0u;
    assert(hyr_broadphase_init(&world) == HYR_BROADPHASE_OK);
    assert(hyr_broadphase_add(&world, 10u, 2u,
        (HyrAabb2){0, 0, (int32_t)(3u * Q16), (int32_t)(3u * Q16)},
        1u, 0x0fu) == HYR_BROADPHASE_OK);
    assert(hyr_broadphase_add(&world, 5u, 3u,
        (HyrAabb2){(int32_t)(2u * Q16), (int32_t)(2u * Q16),
            (int32_t)(4u * Q16), (int32_t)(4u * Q16)},
        2u, 1u) == HYR_BROADPHASE_OK);
    assert(hyr_broadphase_add(&world, 20u, 1u,
        (HyrAabb2){(int32_t)(5u * Q16), (int32_t)(5u * Q16),
            (int32_t)(6u * Q16), (int32_t)(6u * Q16)},
        2u, 1u) == HYR_BROADPHASE_OK);
    assert(hyr_broadphase_add(&world, 30u, 1u,
        (HyrAabb2){(int32_t)(1u * Q16), (int32_t)(1u * Q16),
            (int32_t)(2u * Q16), (int32_t)(2u * Q16)},
        4u, 1u) == HYR_BROADPHASE_OK);
    assert(hyr_broadphase_add(&world, 10u, 3u,
        (HyrAabb2){0, 0, (int32_t)Q16, (int32_t)Q16}, 1u, 1u)
        == HYR_BROADPHASE_EXISTS);
    assert(hyr_broadphase_add(&world, 99u, 1u,
        (HyrAabb2){0, 0, 0, (int32_t)Q16}, 1u, 1u)
        == HYR_BROADPHASE_INVALID);

    memset(pairs, 0x5a, sizeof(pairs));
    const HyrBroadphasePair sentinel_pair = pairs[0];
    assert(hyr_broadphase_build_pairs(&world, pairs, 1u, &required_pairs)
        == HYR_BROADPHASE_BUFFER_SMALL);
    assert(required_pairs == 2u);
    assert(memcmp(&pairs[0], &sentinel_pair, sizeof(sentinel_pair)) == 0);
    assert(hyr_broadphase_build_pairs(&world, pairs, 8u, &required_pairs)
        == HYR_BROADPHASE_OK);
    assert(required_pairs == 2u);
    assert(pairs[0].first_entity_id == 10u && pairs[0].second_entity_id == 30u);
    assert(pairs[1].first_entity_id == 5u && pairs[1].second_entity_id == 10u);

    memset(ids, 0x5a, sizeof(ids));
    const uint32_t sentinel_id = ids[0];
    assert(hyr_broadphase_query(&world,
        (HyrAabb2){0, 0, (int32_t)(4u * Q16), (int32_t)(4u * Q16)},
        1u, 0x0fu, ids, 2u, &required_ids) == HYR_BROADPHASE_BUFFER_SMALL);
    assert(required_ids == 3u && ids[0] == sentinel_id);
    assert(hyr_broadphase_query(&world,
        (HyrAabb2){0, 0, (int32_t)(4u * Q16), (int32_t)(4u * Q16)},
        1u, 0x0fu, ids, 8u, &required_ids) == HYR_BROADPHASE_OK);
    assert(required_ids == 3u);
    assert(ids[0] == 5u && ids[1] == 10u && ids[2] == 30u);
    assert(hyr_broadphase_update(&world, 10u, 99u,
        (HyrAabb2){0, 0, (int32_t)Q16, (int32_t)Q16}) == HYR_BROADPHASE_STALE);
    assert(hyr_broadphase_update(&world, 10u, 2u,
        (HyrAabb2){(int32_t)(8u * Q16), 0,
            (int32_t)(9u * Q16), (int32_t)Q16}) == HYR_BROADPHASE_OK);
    assert(hyr_broadphase_build_pairs(&world, pairs, 8u, &required_pairs)
        == HYR_BROADPHASE_OK);
    assert(required_pairs == 0u);
    assert(hyr_broadphase_remove(&world, 10u, 99u) == HYR_BROADPHASE_STALE);
    assert(hyr_broadphase_remove(&world, 10u, 2u) == HYR_BROADPHASE_OK);
    assert(world.active_count == 3u);
}

static void test_navgrid_astar(void) {
    HyrNavGrid grid;
    HyrNavWorkspace workspace;
    uint32_t path[HYR_NAV_MAX_CELLS];
    size_t required = 0u;
    uint32_t total_cost = 0u;
    uint32_t revision = 0u;
    assert(hyr_nav_grid_init(&grid, 7u, 7u, 1u) == HYR_NAV_OK);
    for (uint16_t y = 0u; y < 6u; ++y) {
        assert(hyr_nav_grid_set_cell(&grid, 3u, y, 0, 0u) == HYR_NAV_OK);
    }
    const uint32_t start = 0u;
    const uint32_t goal = 6u;
    uint32_t small_path[4] = {0x5a5a5a5au, 0x5a5a5a5au, 0x5a5a5a5au, 0x5a5a5a5au};
    assert(hyr_nav_find_path(&grid, &workspace, start, goal, 0,
        small_path, 4u, &required, &total_cost, &revision) == HYR_NAV_BUFFER_SMALL);
    assert(required == 19u && total_cost == 180u && revision == grid.revision);
    for (size_t i = 0u; i < 4u; ++i) assert(small_path[i] == 0x5a5a5a5au);
    assert(hyr_nav_find_path(&grid, &workspace, start, goal, 0,
        path, HYR_NAV_MAX_CELLS, &required, &total_cost, &revision) == HYR_NAV_OK);
    assert(required == 19u && path[0] == start && path[required - 1u] == goal);
    assert(total_cost == 180u);
    for (size_t i = 0u; i < required; ++i) {
        const uint16_t x = (uint16_t)(path[i] % grid.width);
        const uint16_t y = (uint16_t)(path[i] / grid.width);
        int walkable = 0;
        uint16_t cell_cost = 0u;
        assert(hyr_nav_grid_get_cell(&grid, x, y, &walkable, &cell_cost) == HYR_NAV_OK);
        assert(walkable == 1 && cell_cost == 1u);
        if (i != 0u) {
            const uint32_t previous = path[i - 1u];
            const uint32_t dx = x > previous % grid.width
                ? x - previous % grid.width : previous % grid.width - x;
            const uint32_t dy = y > previous / grid.width
                ? y - previous / grid.width : previous / grid.width - y;
            assert(dx + dy == 1u);
        }
    }

    HyrNavGrid diagonal;
    assert(hyr_nav_grid_init(&diagonal, 3u, 3u, 1u) == HYR_NAV_OK);
    assert(hyr_nav_find_path(&diagonal, &workspace, 0u, 8u, 1,
        path, HYR_NAV_MAX_CELLS, &required, &total_cost, &revision) == HYR_NAV_OK);
    assert(required == 3u && total_cost == 28u);
    assert(path[0] == 0u && path[1] == 4u && path[2] == 8u);

    /* A diagonal step cannot cut through two blocked orthogonal neighbours. */
    assert(hyr_nav_grid_set_cell(&diagonal, 1u, 0u, 0, 0u) == HYR_NAV_OK);
    assert(hyr_nav_grid_set_cell(&diagonal, 0u, 1u, 0, 0u) == HYR_NAV_OK);
    assert(hyr_nav_find_path(&diagonal, &workspace, 0u, 4u, 1,
        path, HYR_NAV_MAX_CELLS, &required, &total_cost, &revision) == HYR_NAV_NO_PATH);
    assert(required == 0u && total_cost == 0u);

    assert(hyr_nav_grid_set_cell(&diagonal, 0u, 1u, 1, 1u) == HYR_NAV_OK);
    assert(hyr_nav_find_path(&diagonal, &workspace, 0u, 8u, 1,
        path, HYR_NAV_MAX_CELLS, &required, &total_cost, &revision) == HYR_NAV_OK);
    assert(required >= 3u && revision == diagonal.revision);
}

static void test_event_bus_order_and_atomic_drain(void) {
    HyrEventBus bus;
    HyrEvent drained[4];
    HyrEvent peeked;
    size_t required = 0u;
    assert(hyr_event_bus_init(&bus) == HYR_EVENT_OK);
    HyrEvent first = {0};
    first.tick = 1u;
    first.type_id = 100u;
    first.source_id = 10u;
    first.source_generation = 2u;
    first.payload_size = 3u;
    first.payload[0] = 1u;
    first.payload[1] = 2u;
    first.payload[2] = 3u;
    assert(hyr_event_publish(&bus, first) == HYR_EVENT_OK);
    HyrEvent second = {0};
    second.tick = 1u;
    second.type_id = 200u;
    second.correlation_id = 99u;
    second.payload_size = 1u;
    second.payload[0] = 7u;
    assert(hyr_event_publish(&bus, second) == HYR_EVENT_OK);
    HyrEvent third = {0};
    third.tick = 2u;
    third.type_id = 300u;
    third.source_id = 12u;
    third.source_generation = 1u;
    assert(hyr_event_publish(&bus, third) == HYR_EVENT_OK);
    assert(hyr_event_pending_count(&bus) == 3u);
    assert(hyr_event_peek(&bus, 0u, &peeked) == HYR_EVENT_OK);
    assert(peeked.sequence == 1u && peeked.type_id == 100u);
    assert(hyr_event_publish(&bus, (HyrEvent){.tick=0u,.type_id=9u})
        == HYR_EVENT_ORDER);

    memset(drained, 0x5a, sizeof(drained));
    uint8_t sentinel[sizeof(HyrEvent)];
    memcpy(sentinel, &drained[0], sizeof(sentinel));
    assert(hyr_event_drain_through(&bus, 1u, drained, 1u, &required)
        == HYR_EVENT_BUFFER_SMALL);
    assert(required == 2u && hyr_event_pending_count(&bus) == 3u);
    assert(memcmp(&drained[0], sentinel, sizeof(sentinel)) == 0);
    assert(hyr_event_drain_through(&bus, 1u, drained, 4u, &required)
        == HYR_EVENT_OK);
    assert(required == 2u && drained[0].sequence == 1u && drained[1].sequence == 2u);
    assert(drained[0].payload[3] == 0u && drained[1].payload[1] == 0u);
    assert(hyr_event_pending_count(&bus) == 1u);
    assert(hyr_event_drain_through(&bus, 1u, drained, 4u, &required)
        == HYR_EVENT_ORDER);
    assert(hyr_event_publish(&bus, (HyrEvent){.tick=1u,.type_id=400u})
        == HYR_EVENT_ORDER);
    assert(hyr_event_drain_through(&bus, 2u, drained, 4u, &required)
        == HYR_EVENT_OK);
    assert(required == 1u && drained[0].type_id == 300u);
    /* Caller buffers may not alias mutable bus storage or each other. */
    assert(hyr_event_publish(&bus, (HyrEvent){.tick=3u,.type_id=500u})
        == HYR_EVENT_OK);
    assert(hyr_event_peek(&bus, 0u, &bus.queue[0]) == HYR_EVENT_INVALID);
    assert(hyr_event_drain_through(&bus, 3u, &bus.queue[0], 1u, &required)
        == HYR_EVENT_INVALID);
    union {
        HyrEvent event;
        size_t required;
    } overlapping_output;
    memset(&overlapping_output, 0, sizeof(overlapping_output));
    assert(hyr_event_drain_through(&bus, 3u, &overlapping_output.event,
        1u, &overlapping_output.required) == HYR_EVENT_INVALID);
    assert(hyr_event_pending_count(&bus) == 1u);

    hyr_event_bus_clear(&bus);
    assert(hyr_event_pending_count(&bus) == 0u);
    /* Clear is a queue flush, not a timeline reset. */
    assert(hyr_event_publish(&bus, (HyrEvent){.tick=2u,.type_id=501u})
        == HYR_EVENT_ORDER);
    assert(hyr_event_publish(&bus, (HyrEvent){.tick=4u,.type_id=501u})
        == HYR_EVENT_OK);
    assert(hyr_event_peek(&bus, 0u, &peeked) == HYR_EVENT_OK);
    assert(peeked.sequence == 5u && peeked.type_id == 501u);
}

typedef struct TraceState {
    uint32_t *values;
    size_t *count;
    uint32_t value;
    int fail;
} TraceState;

static int trace_callback(void *user, uint64_t tick) {
    TraceState *trace = (TraceState *)user;
    if (trace == NULL || tick != 77u) return 1;
    trace->values[(*trace->count)++] = trace->value;
    return trace->fail;
}

static void test_system_scheduler(void) {
    HyrSystemPlan plan;
    HyrSystemRunReport report;
    uint32_t order[8] = {0};
    size_t count = 0u;
    TraceState traces[4] = {
        {order, &count, 10u, 0},
        {order, &count, 20u, 0},
        {order, &count, 30u, 0},
        {order, &count, 15u, 0}
    };
    assert(hyr_system_plan_init(&plan) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, (HyrSystemDesc){
        10u, 0u, 1u, {0u}, trace_callback, &traces[0], HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u
    }) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, (HyrSystemDesc){
        20u, 1u, 0u, {0u}, trace_callback, &traces[1], HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u
    }) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, (HyrSystemDesc){
        30u, 2u, 0u, {0u}, trace_callback, &traces[2], HYR_SYSTEM_PHASE_PHYSICS, 0u, 0u
    }) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, (HyrSystemDesc){
        15u, 4u, 0u, {0u}, trace_callback, &traces[3], HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u
    }) == HYR_SYSTEM_OK);
    assert(hyr_system_plan_build(&plan) == HYR_SYSTEM_OK);
    assert(plan.batch_count == 3u);
    assert(hyr_system_plan_run(&plan, 77u, &report) == HYR_SYSTEM_OK);
    assert(report.completed == 4u && report.batches_completed == 3u);
    assert(count == 4u);
    assert(order[0] == 10u && order[1] == 15u && order[2] == 20u && order[3] == 30u);

    HyrSystemPlan cycle;
    assert(hyr_system_plan_init(&cycle) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&cycle, (HyrSystemDesc){
        1u, 0u, 0u, {2u}, trace_callback, &traces[0], HYR_SYSTEM_PHASE_SIMULATION, 1u, 0u
    }) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&cycle, (HyrSystemDesc){
        2u, 0u, 0u, {1u}, trace_callback, &traces[1], HYR_SYSTEM_PHASE_SIMULATION, 1u, 0u
    }) == HYR_SYSTEM_OK);
    assert(hyr_system_plan_build(&cycle) == HYR_SYSTEM_CYCLE);
}

int main(void) {
    test_input_motion_and_focus();
    test_combat_hit_block_clash_and_pushboxes();
    test_ai_utility_selection();
    test_particles_and_camera();
    test_system_scheduler();
    test_broadphase_pairs_and_queries();
    test_navgrid_astar();
    test_event_bus_order_and_atomic_drain();
    puts("HYR extended runtime tests: PASS");
    return 0;
}
