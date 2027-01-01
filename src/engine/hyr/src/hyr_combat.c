#include "hyr/hyr_combat.h"

#include <limits.h>
#include <string.h>

typedef struct PendingEffect {
    uint32_t damage;
    uint16_t hitstun;
    uint16_t blockstun;
    uint16_t hitstop;
    int32_t pushback;
    uint8_t knockdown;
    uint8_t was_hit;
} PendingEffect;

static int combat_valid(const HyrCombatWorld *world) {
    return world != NULL && world->initialized == 1u;
}

static int move_valid(const HyrMoveDef *move) {
    if (move == NULL || move->move_id == 0u || move->command_mask == 0u || move->class_mask == 0u ||
        move->total_frames == 0u || move->startup_frames > move->active_first ||
        move->active_first >= move->active_end || move->active_end > move->recovery_end ||
        move->recovery_end > move->total_frames || move->damage > HYR_COMBAT_MAX_HEALTH ||
        move->hitstun_frames == 0u || move->hitbox_count == 0u ||
        move->hitbox_count > HYR_COMBAT_MAX_HITBOXES || move->pushback_q16 < 0 ||
        (move->flags & (uint8_t)~UINT8_C(0x3f)) != 0u ||
        move->reserved[0] != 0u || move->reserved[1] != 0u) return 0;
    for (uint32_t i = 0u; i < move->hitbox_count; ++i) {
        const HyrCombatHitbox *hitbox = &move->hitboxes[i];
        if (hitbox->half_width <= 0 || hitbox->half_height <= 0 ||
            hitbox->first_frame >= hitbox->end_frame ||
            hitbox->end_frame > move->total_frames ||
            hitbox->reserved[0] != 0u || hitbox->reserved[1] != 0u ||
            hitbox->reserved[2] != 0u) return 0;
    }
    return 1;
}

static int find_fighter_index(const HyrCombatWorld *world, uint32_t fighter_id) {
    for (uint32_t i = 0u; i < world->fighter_count; ++i) {
        if (world->fighters[i].fighter_id == fighter_id) return (int)i;
    }
    return -1;
}

static const HyrMoveDef *find_move(const HyrCombatWorld *world, uint32_t move_id) {
    for (uint32_t i = 0u; i < world->move_count; ++i) {
        if (world->moves[i].move_id == move_id) return &world->moves[i];
    }
    return NULL;
}

static HyrMoveDef *find_move_mut(HyrCombatWorld *world, uint32_t move_id) {
    for (uint32_t i = 0u; i < world->move_count; ++i) {
        if (world->moves[i].move_id == move_id) return &world->moves[i];
    }
    return NULL;
}

HyrCombatStatus hyr_combat_init(HyrCombatWorld *world, uint32_t block_action_bit) {
    if (world == NULL || block_action_bit >= HYR_INPUT_MAX_ACTIONS) return HYR_COMBAT_INVALID;
    memset(world, 0, sizeof(*world));
    world->block_action_bit = block_action_bit;
    world->initialized = 1u;
    return HYR_COMBAT_OK;
}

HyrCombatStatus hyr_combat_register_move(HyrCombatWorld *world, HyrMoveDef move) {
    if (!combat_valid(world) || !move_valid(&move)) return HYR_COMBAT_INVALID;
    if (find_move(world, move.move_id) != NULL) return HYR_COMBAT_STATE;
    if (world->move_count >= HYR_COMBAT_MAX_MOVES) return HYR_COMBAT_CAPACITY;
    world->moves[world->move_count++] = move;
    return HYR_COMBAT_OK;
}

HyrCombatStatus hyr_combat_add_fighter(
    HyrCombatWorld *world, uint32_t fighter_id, uint32_t team_id,
    int32_t x_q16, int32_t y_q16, int facing_right, uint32_t health,
    int32_t push_half_width_q16) {
    if (!combat_valid(world) || fighter_id == 0u || health == 0u ||
        health > HYR_COMBAT_MAX_HEALTH || push_half_width_q16 <= 0) return HYR_COMBAT_INVALID;
    if (find_fighter_index(world, fighter_id) >= 0) return HYR_COMBAT_STATE;
    if (world->fighter_count >= HYR_COMBAT_MAX_FIGHTERS) return HYR_COMBAT_CAPACITY;
    HyrFighter fighter = {0};
    fighter.fighter_id = fighter_id;
    fighter.team_id = team_id;
    fighter.x_q16 = x_q16;
    fighter.y_q16 = y_q16;
    fighter.push_half_width_q16 = push_half_width_q16;
    fighter.health = health;
    fighter.max_health = health;
    fighter.facing_right = facing_right != 0 ? 1u : 0u;
    fighter.state = HYR_FIGHTER_IDLE;
    fighter.hurtbox_count = 1u;
    fighter.hurtboxes[0] = (HyrCombatHurtbox){
        0, 0, push_half_width_q16, push_half_width_q16, 1u, {0, 0, 0}
    };
    world->fighters[world->fighter_count++] = fighter;
    return HYR_COMBAT_OK;
}

HyrCombatStatus hyr_combat_set_hurtbox(
    HyrCombatWorld *world, uint32_t fighter_id, uint32_t index,
    HyrCombatHurtbox hurtbox) {
    if (!combat_valid(world) || index >= HYR_COMBAT_MAX_HURTBOXES ||
        hurtbox.half_width <= 0 || hurtbox.half_height <= 0 ||
        hurtbox.enabled > 1u || hurtbox.reserved[0] != 0u ||
        hurtbox.reserved[1] != 0u || hurtbox.reserved[2] != 0u) return HYR_COMBAT_INVALID;
    const int position = find_fighter_index(world, fighter_id);
    if (position < 0) return HYR_COMBAT_NOT_FOUND;
    HyrFighter *fighter = &world->fighters[(uint32_t)position];
    fighter->hurtboxes[index] = hurtbox;
    if (index >= fighter->hurtbox_count) fighter->hurtbox_count = (uint8_t)(index + 1u);
    return HYR_COMBAT_OK;
}

HyrCombatStatus hyr_combat_set_guarding(
    HyrCombatWorld *world, uint32_t fighter_id, int guarding) {
    if (!combat_valid(world) || (guarding != 0 && guarding != 1)) return HYR_COMBAT_INVALID;
    const int index = find_fighter_index(world, fighter_id);
    if (index < 0) return HYR_COMBAT_NOT_FOUND;
    world->fighters[(uint32_t)index].guarding = guarding != 0 ? 1u : 0u;
    return HYR_COMBAT_OK;
}

HyrCombatStatus hyr_combat_start_move(
    HyrCombatWorld *world, uint32_t fighter_id, uint32_t move_id) {
    if (!combat_valid(world)) return HYR_COMBAT_INVALID;
    const int index = find_fighter_index(world, fighter_id);
    const HyrMoveDef *move = find_move(world, move_id);
    if (index < 0 || move == NULL) return HYR_COMBAT_NOT_FOUND;
    HyrFighter *fighter = &world->fighters[(uint32_t)index];
    if (fighter->health == 0u || fighter->hitstop_remaining != 0u ||
        fighter->hitstun_remaining != 0u || fighter->blockstun_remaining != 0u ||
        fighter->state == HYR_FIGHTER_KO || fighter->state == HYR_FIGHTER_KNOCKDOWN) {
        return HYR_COMBAT_STATE;
    }
    if (fighter->state == HYR_FIGHTER_STARTUP || fighter->state == HYR_FIGHTER_ACTIVE) {
        return HYR_COMBAT_STATE;
    }
    if (fighter->state == HYR_FIGHTER_RECOVERY &&
        (move->cancel_mask & fighter->current_move_class) == 0u) return HYR_COMBAT_STATE;
    fighter->current_move_id = move_id;
    fighter->current_move_class = move->class_mask;
    fighter->move_frame = 0u;
    fighter->state_ticks = 0u;
    fighter->hit_targets_mask = 0u;
    fighter->state = move->active_first == 0u ? HYR_FIGHTER_ACTIVE : HYR_FIGHTER_STARTUP;
    return HYR_COMBAT_OK;
}

static int rects_overlap(
    int32_t ax, int32_t ay, int32_t ahw, int32_t ahh,
    int32_t bx, int32_t by, int32_t bhw, int32_t bhh) {
    const int64_t a_left = (int64_t)ax - ahw;
    const int64_t a_right = (int64_t)ax + ahw;
    const int64_t a_top = (int64_t)ay - ahh;
    const int64_t a_bottom = (int64_t)ay + ahh;
    const int64_t b_left = (int64_t)bx - bhw;
    const int64_t b_right = (int64_t)bx + bhw;
    const int64_t b_top = (int64_t)by - bhh;
    const int64_t b_bottom = (int64_t)by + bhh;
    return a_left < b_right && a_right > b_left &&
        a_top < b_bottom && a_bottom > b_top;
}

static int hitbox_hurts(
    const HyrFighter *attacker, const HyrCombatHitbox *hitbox,
    const HyrFighter *defender) {
    const int32_t facing = attacker->facing_right != 0u ? 1 : -1;
    const int64_t hit_x = (int64_t)attacker->x_q16 + (int64_t)facing * hitbox->offset_x;
    const int64_t hit_y = (int64_t)attacker->y_q16 + hitbox->offset_y;
    for (uint32_t i = 0u; i < defender->hurtbox_count; ++i) {
        const HyrCombatHurtbox *hurtbox = &defender->hurtboxes[i];
        if (hurtbox->enabled != 1u) continue;
        const int64_t hurt_x = (int64_t)defender->x_q16 + hurtbox->offset_x;
        const int64_t hurt_y = (int64_t)defender->y_q16 + hurtbox->offset_y;
        if (hit_x < INT32_MIN || hit_x > INT32_MAX ||
            hit_y < INT32_MIN || hit_y > INT32_MAX ||
            hurt_x < INT32_MIN || hurt_x > INT32_MAX ||
            hurt_y < INT32_MIN || hurt_y > INT32_MAX) continue;
        if (rects_overlap((int32_t)hit_x, (int32_t)hit_y,
            hitbox->half_width, hitbox->half_height,
            (int32_t)hurt_x, (int32_t)hurt_y,
            hurtbox->half_width, hurtbox->half_height)) return 1;
    }
    return 0;
}

static int move_is_active(const HyrFighter *fighter, const HyrMoveDef *move) {
    return fighter->current_move_id == move->move_id &&
        fighter->move_frame >= move->active_first &&
        fighter->move_frame < move->active_end;
}

static int find_active_hitbox(
    const HyrFighter *fighter, const HyrMoveDef *move,
    const HyrFighter *defender) {
    for (uint32_t i = 0u; i < move->hitbox_count; ++i) {
        const HyrCombatHitbox *hitbox = &move->hitboxes[i];
        if (fighter->move_frame < hitbox->first_frame ||
            fighter->move_frame >= hitbox->end_frame) continue;
        if (hitbox_hurts(fighter, hitbox, defender)) return 1;
    }
    return 0;
}

static int push_event(
    HyrCombatEvent *events, size_t capacity, size_t *count, HyrCombatEvent event) {
    if (*count >= capacity) return 0;
    events[*count] = event;
    ++*count;
    return 1;
}

static void update_move_phase(HyrFighter *fighter, const HyrMoveDef *move) {
    if (fighter->state != HYR_FIGHTER_STARTUP &&
        fighter->state != HYR_FIGHTER_ACTIVE &&
        fighter->state != HYR_FIGHTER_RECOVERY) return;
    if (fighter->move_frame < move->active_first) fighter->state = HYR_FIGHTER_STARTUP;
    else if (fighter->move_frame < move->active_end) fighter->state = HYR_FIGHTER_ACTIVE;
    else fighter->state = HYR_FIGHTER_RECOVERY;
}

static void update_timers(HyrFighter *fighter) {
    if (fighter->hitstop_remaining != 0u) {
        --fighter->hitstop_remaining;
        return;
    }
    if (fighter->hitstun_remaining != 0u) {
        --fighter->hitstun_remaining;
        if (fighter->hitstun_remaining == 0u) fighter->state = HYR_FIGHTER_IDLE;
        return;
    }
    if (fighter->blockstun_remaining != 0u) {
        --fighter->blockstun_remaining;
        if (fighter->blockstun_remaining == 0u) fighter->state = HYR_FIGHTER_IDLE;
    }
}

static void try_input_moves(
    HyrCombatWorld *world, const HyrInputFrame *inputs, size_t input_count,
    HyrCombatEvent *events, size_t event_capacity, size_t *event_count) {
    for (uint32_t fighter_index = 0u; fighter_index < world->fighter_count; ++fighter_index) {
        HyrFighter *fighter = &world->fighters[fighter_index];
        if (fighter_index >= input_count) continue;
        const uint32_t pressed = inputs[fighter_index].pressed;
        const uint32_t guard_mask = UINT32_C(1) << world->block_action_bit;
        fighter->guarding = (inputs[fighter_index].buttons & guard_mask) != 0u ? 1u : 0u;
        if (pressed == 0u) continue;
        const HyrMoveDef *selected = NULL;
        for (uint32_t m = 0u; m < world->move_count; ++m) {
            const HyrMoveDef *candidate = &world->moves[m];
            if ((pressed & candidate->command_mask) != candidate->command_mask) continue;
            if (fighter->state == HYR_FIGHTER_RECOVERY &&
                (candidate->cancel_mask & fighter->current_move_class) == 0u) continue;
            if (fighter->state != HYR_FIGHTER_IDLE && fighter->state != HYR_FIGHTER_RECOVERY) continue;
            if (selected == NULL || candidate->priority > selected->priority ||
                (candidate->priority == selected->priority && candidate->move_id < selected->move_id)) {
                selected = candidate;
            }
        }
        if (selected != NULL && hyr_combat_start_move(world, fighter->fighter_id,
            selected->move_id) == HYR_COMBAT_OK) {
            (void)push_event(events, event_capacity, event_count, (HyrCombatEvent){
                world->tick, fighter->fighter_id, 0u, selected->move_id,
                0u, selected->total_frames, HYR_COMBAT_EVENT_MOVE_START, 0u
            });
        }
    }
}

static void resolve_contacts(
    HyrCombatWorld *world, PendingEffect effects[HYR_COMBAT_MAX_FIGHTERS],
    uint8_t contact_mask[HYR_COMBAT_MAX_FIGHTERS],
    HyrCombatEvent *events, size_t event_capacity, size_t *event_count) {
    /* Clash is resolved before damage so simultaneous active attacks trade deterministically. */
    for (uint32_t a = 0u; a < world->fighter_count; ++a) {
        HyrFighter *left = &world->fighters[a];
        if (left->health == 0u || left->current_move_id == 0u || left->hitstop_remaining != 0u) continue;
        const HyrMoveDef *left_move = find_move(world, left->current_move_id);
        if (left_move == NULL || (left_move->flags & HYR_MOVE_CLASHABLE) == 0u ||
            !move_is_active(left, left_move)) continue;
        for (uint32_t b = a + 1u; b < world->fighter_count; ++b) {
            HyrFighter *right = &world->fighters[b];
            if (right->health == 0u || right->team_id == left->team_id ||
                right->current_move_id == 0u || right->hitstop_remaining != 0u) continue;
            const HyrMoveDef *right_move = find_move(world, right->current_move_id);
            if (right_move == NULL || (right_move->flags & HYR_MOVE_CLASHABLE) == 0u ||
                !move_is_active(right, right_move)) continue;
            if (!find_active_hitbox(left, left_move, right) ||
                !find_active_hitbox(right, right_move, left)) continue;
            contact_mask[a] |= (uint8_t)(UINT8_C(1) << b);
            contact_mask[b] |= (uint8_t)(UINT8_C(1) << a);
            left->hit_targets_mask |= UINT32_C(1) << b;
            right->hit_targets_mask |= UINT32_C(1) << a;
            if (left->hitstop_remaining < left_move->hitstop_frames) left->hitstop_remaining = left_move->hitstop_frames;
            if (left->hitstop_remaining < right_move->hitstop_frames) left->hitstop_remaining = right_move->hitstop_frames;
            if (right->hitstop_remaining < right_move->hitstop_frames) right->hitstop_remaining = right_move->hitstop_frames;
            if (right->hitstop_remaining < left_move->hitstop_frames) right->hitstop_remaining = left_move->hitstop_frames;
            if (left->move_frame < left_move->active_end - 1u) left->move_frame = (uint16_t)(left_move->active_end - 1u);
            if (right->move_frame < right_move->active_end - 1u) right->move_frame = (uint16_t)(right_move->active_end - 1u);
            (void)push_event(events, event_capacity, event_count, (HyrCombatEvent){
                world->tick, left->fighter_id, right->fighter_id, left_move->move_id,
                0u, left->hitstop_remaining, HYR_COMBAT_EVENT_CLASH, 0u
            });
        }
    }
    for (uint32_t a = 0u; a < world->fighter_count; ++a) {
        HyrFighter *attacker = &world->fighters[a];
        if (attacker->health == 0u || attacker->hitstop_remaining != 0u ||
            attacker->current_move_id == 0u) continue;
        const HyrMoveDef *move = find_move(world, attacker->current_move_id);
        if (move == NULL || !move_is_active(attacker, move)) continue;
        for (uint32_t d = 0u; d < world->fighter_count; ++d) {
            if (a == d || (contact_mask[a] & (UINT8_C(1) << d)) != 0u ||
                (attacker->hit_targets_mask & (UINT32_C(1) << d)) != 0u) continue;
            HyrFighter *defender = &world->fighters[d];
            if (defender->health == 0u || defender->team_id == attacker->team_id ||
                defender->hitstop_remaining != 0u) continue;
            if (!find_active_hitbox(attacker, move, defender)) continue;
            const int blocked = defender->guarding != 0u &&
                (move->flags & HYR_MOVE_UNBLOCKABLE) == 0u;
            attacker->hit_targets_mask |= UINT32_C(1) << d;
            contact_mask[a] |= (uint8_t)(UINT8_C(1) << d);
            if (attacker->hitstop_remaining < move->hitstop_frames) {
                attacker->hitstop_remaining = move->hitstop_frames;
            }
            PendingEffect *effect = &effects[d];
            effect->was_hit = 1u;
            if (blocked != 0) {
                effect->blockstun = move->blockstun_frames;
                effect->hitstop = move->hitstop_frames;
                (void)push_event(events, event_capacity, event_count, (HyrCombatEvent){
                    world->tick, attacker->fighter_id, defender->fighter_id,
                    move->move_id, 0u, move->blockstun_frames,
                    HYR_COMBAT_EVENT_BLOCK, move->flags
                });
            } else {
                effect->damage = effect->damage > UINT32_MAX - move->damage
                    ? UINT32_MAX : effect->damage + move->damage;
                effect->hitstun = move->hitstun_frames;
                effect->hitstop = move->hitstop_frames;
                effect->pushback = move->pushback_q16;
                effect->knockdown = (move->flags & HYR_MOVE_KNOCKDOWN) != 0u ? 1u : 0u;
                (void)push_event(events, event_capacity, event_count, (HyrCombatEvent){
                    world->tick, attacker->fighter_id, defender->fighter_id,
                    move->move_id, move->damage, move->hitstun_frames,
                    HYR_COMBAT_EVENT_HIT, move->flags
                });
            }
        }
    }
    (void)contact_mask;
}

static void apply_effects(
    HyrCombatWorld *world, const PendingEffect effects[HYR_COMBAT_MAX_FIGHTERS],
    HyrCombatEvent *events, size_t event_capacity, size_t *event_count) {
    for (uint32_t i = 0u; i < world->fighter_count; ++i) {
        HyrFighter *fighter = &world->fighters[i];
        const PendingEffect *effect = &effects[i];
        if (effect->was_hit == 0u) continue;
        if (effect->damage >= fighter->health) fighter->health = 0u;
        else fighter->health -= effect->damage;
        if (effect->hitstun > fighter->hitstun_remaining) {
            fighter->hitstun_remaining = effect->hitstun;
        }
        if (effect->blockstun > fighter->blockstun_remaining) {
            fighter->blockstun_remaining = effect->blockstun;
        }
        if (effect->hitstop > fighter->hitstop_remaining) {
            fighter->hitstop_remaining = effect->hitstop;
        }
        if (effect->knockdown != 0u) fighter->state = HYR_FIGHTER_KNOCKDOWN;
        else if (effect->blockstun != 0u) fighter->state = HYR_FIGHTER_BLOCKSTUN;
        else fighter->state = HYR_FIGHTER_HITSTUN;
        if (fighter->health == 0u) {
            fighter->state = HYR_FIGHTER_KO;
            (void)push_event(events, event_capacity, event_count, (HyrCombatEvent){
                world->tick, 0u, fighter->fighter_id, 0u, 0u, 0u,
                HYR_COMBAT_EVENT_KO, 0u
            });
        }
        const int32_t direction = fighter->facing_right != 0u ? -1 : 1;
        const int64_t moved = (int64_t)fighter->x_q16 +
            (int64_t)direction * effect->pushback;
        if (moved >= INT32_MIN && moved <= INT32_MAX) fighter->x_q16 = (int32_t)moved;
    }
    (void)event_capacity;
}

static HyrCombatStatus resolve_pushboxes(HyrCombatWorld *world) {
    for (uint32_t a = 0u; a < world->fighter_count; ++a) {
        HyrFighter *left = &world->fighters[a];
        if (left->health == 0u || left->state == HYR_FIGHTER_KO) continue;
        for (uint32_t b = a + 1u; b < world->fighter_count; ++b) {
            HyrFighter *right = &world->fighters[b];
            if (right->health == 0u || right->state == HYR_FIGHTER_KO) continue;
            const int64_t dx = (int64_t)right->x_q16 - left->x_q16;
            const int64_t distance = dx < 0 ? -dx : dx;
            const int64_t required = (int64_t)left->push_half_width_q16 +
                right->push_half_width_q16;
            if (distance >= required) continue;
            const int64_t overlap = required - distance;
            const int64_t left_correction = (overlap + 1) / 2;
            const int64_t right_correction = overlap - left_correction;
            int64_t left_x = left->x_q16;
            int64_t right_x = right->x_q16;
            if (dx > 0 || (dx == 0 && left->fighter_id < right->fighter_id)) {
                left_x -= left_correction;
                right_x += right_correction;
            } else {
                left_x += left_correction;
                right_x -= right_correction;
            }
            if (left_x < INT32_MIN || left_x > INT32_MAX ||
                right_x < INT32_MIN || right_x > INT32_MAX) return HYR_COMBAT_INVALID;
            left->x_q16 = (int32_t)left_x;
            right->x_q16 = (int32_t)right_x;
        }
    }
    return HYR_COMBAT_OK;
}

static void advance_attackers(HyrCombatWorld *world,
    const uint16_t hitstop_before[HYR_COMBAT_MAX_FIGHTERS],
    const uint16_t hitstun_before[HYR_COMBAT_MAX_FIGHTERS],
    const uint16_t blockstun_before[HYR_COMBAT_MAX_FIGHTERS],
    HyrCombatEvent *events, size_t event_capacity, size_t *event_count) {
    for (uint32_t i = 0u; i < world->fighter_count; ++i) {
        HyrFighter *fighter = &world->fighters[i];
        if (fighter->health == 0u) continue;
        if (hitstop_before[i] != 0u) {
            /* A newly extended hitstop is not consumed by the tick that creates it. */
            if (fighter->hitstop_remaining != 0u &&
                fighter->hitstop_remaining <= hitstop_before[i]) {
                --fighter->hitstop_remaining;
            }
            continue;
        }
        if (fighter->hitstop_remaining != 0u) continue;
        if (hitstun_before[i] != 0u || blockstun_before[i] != 0u) {
            if (fighter->hitstun_remaining > hitstun_before[i] ||
                fighter->blockstun_remaining > blockstun_before[i]) continue;
            update_timers(fighter);
            continue;
        }
        if (fighter->hitstun_remaining != 0u || fighter->blockstun_remaining != 0u) {
            /* Newly applied stun begins after the current simulation tick. */
            continue;
        }
        if (fighter->current_move_id == 0u) continue;
        const HyrMoveDef *move = find_move(world, fighter->current_move_id);
        if (move == NULL) {
            fighter->current_move_id = 0u;
            fighter->state = HYR_FIGHTER_IDLE;
            continue;
        }
        if (fighter->move_frame + 1u >= move->total_frames) {
            const uint32_t ended_move = fighter->current_move_id;
            fighter->current_move_id = 0u;
            fighter->current_move_class = 0u;
            fighter->move_frame = 0u;
            fighter->state = HYR_FIGHTER_IDLE;
            (void)push_event(events, event_capacity, event_count, (HyrCombatEvent){
                world->tick, fighter->fighter_id, 0u, ended_move, 0u, 0u,
                HYR_COMBAT_EVENT_MOVE_END, 0u
            });
        } else {
            ++fighter->move_frame;
            update_move_phase(fighter, move);
        }
    }
}

HyrCombatStatus hyr_combat_tick(
    HyrCombatWorld *world, const HyrInputFrame *inputs, size_t input_count,
    HyrCombatEvent *events, size_t event_capacity, size_t *required_events) {
    if (!combat_valid(world) || required_events == NULL ||
        (inputs == NULL && input_count != 0u) || (events == NULL && event_capacity != 0u) ||
        input_count > HYR_COMBAT_MAX_FIGHTERS) return HYR_COMBAT_INVALID;
    if (world->tick == UINT64_MAX) return HYR_COMBAT_CAPACITY;
    HyrCombatWorld next = *world;
    HyrCombatEvent pending[HYR_COMBAT_MAX_EVENTS];
    PendingEffect effects[HYR_COMBAT_MAX_FIGHTERS] = {{0}};
    uint8_t contacts[HYR_COMBAT_MAX_FIGHTERS] = {0};
    uint16_t hitstop_before[HYR_COMBAT_MAX_FIGHTERS] = {0};
    uint16_t hitstun_before[HYR_COMBAT_MAX_FIGHTERS] = {0};
    uint16_t blockstun_before[HYR_COMBAT_MAX_FIGHTERS] = {0};
    for (uint32_t i = 0u; i < next.fighter_count; ++i) {
        hitstop_before[i] = next.fighters[i].hitstop_remaining;
        hitstun_before[i] = next.fighters[i].hitstun_remaining;
        blockstun_before[i] = next.fighters[i].blockstun_remaining;
    }
    size_t event_count = 0u;
    if (event_capacity < HYR_COMBAT_MAX_EVENTS && events != NULL) {
        /* The simulation still builds into internal storage; caller capacity is checked before commit. */
    }
    ++next.tick;
    try_input_moves(&next, inputs, input_count, pending, HYR_COMBAT_MAX_EVENTS, &event_count);
    resolve_contacts(&next, effects, contacts, pending, HYR_COMBAT_MAX_EVENTS, &event_count);
    apply_effects(&next, effects, pending, HYR_COMBAT_MAX_EVENTS, &event_count);
    const HyrCombatStatus push_status = resolve_pushboxes(&next);
    if (push_status != HYR_COMBAT_OK) return push_status;
    advance_attackers(&next, hitstop_before, hitstun_before, blockstun_before,
        pending, HYR_COMBAT_MAX_EVENTS, &event_count);
    *required_events = event_count;
    if (event_count > event_capacity || (event_count != 0u && events == NULL)) {
        return HYR_COMBAT_BUFFER_SMALL;
    }
    if (event_count != 0u) memcpy(events, pending, event_count * sizeof(*events));
    *world = next;
    return HYR_COMBAT_OK;
}

HyrCombatStatus hyr_combat_get_fighter(
    const HyrCombatWorld *world, uint32_t fighter_id, HyrFighter *out_fighter) {
    if (!combat_valid(world) || out_fighter == NULL) return HYR_COMBAT_INVALID;
    const int index = find_fighter_index(world, fighter_id);
    if (index < 0) return HYR_COMBAT_NOT_FOUND;
    *out_fighter = world->fighters[(uint32_t)index];
    return HYR_COMBAT_OK;
}
