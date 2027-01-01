#ifndef HYR_COMBAT_H
#define HYR_COMBAT_H

#include "hyr/hyr_input.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_COMBAT_MAX_FIGHTERS 8u
#define HYR_COMBAT_MAX_MOVES 64u
#define HYR_COMBAT_MAX_HITBOXES 8u
#define HYR_COMBAT_MAX_HURTBOXES 4u
#define HYR_COMBAT_MAX_EVENTS 128u
#define HYR_COMBAT_MAX_HEALTH 1000000u

typedef enum HyrCombatStatus {
    HYR_COMBAT_OK = 0,
    HYR_COMBAT_INVALID,
    HYR_COMBAT_CAPACITY,
    HYR_COMBAT_NOT_FOUND,
    HYR_COMBAT_STATE,
    HYR_COMBAT_BUFFER_SMALL
} HyrCombatStatus;

typedef enum HyrFighterState {
    HYR_FIGHTER_IDLE = 0,
    HYR_FIGHTER_STARTUP,
    HYR_FIGHTER_ACTIVE,
    HYR_FIGHTER_RECOVERY,
    HYR_FIGHTER_HITSTUN,
    HYR_FIGHTER_BLOCKSTUN,
    HYR_FIGHTER_KNOCKDOWN,
    HYR_FIGHTER_KO
} HyrFighterState;

typedef enum HyrCombatEventKind {
    HYR_COMBAT_EVENT_MOVE_START = 1,
    HYR_COMBAT_EVENT_MOVE_END,
    HYR_COMBAT_EVENT_HIT,
    HYR_COMBAT_EVENT_BLOCK,
    HYR_COMBAT_EVENT_CLASH,
    HYR_COMBAT_EVENT_KO
} HyrCombatEventKind;

enum {
    HYR_MOVE_HIGH = 1u << 0u,
    HYR_MOVE_LOW = 1u << 1u,
    HYR_MOVE_UNBLOCKABLE = 1u << 2u,
    HYR_MOVE_CLASHABLE = 1u << 3u,
    HYR_MOVE_KNOCKDOWN = 1u << 4u,
    HYR_MOVE_AIR_OK = 1u << 5u
};

typedef struct HyrCombatHitbox {
    int32_t offset_x;
    int32_t offset_y;
    int32_t half_width;
    int32_t half_height;
    uint16_t first_frame;
    uint16_t end_frame;
    uint8_t group;
    uint8_t reserved[3];
} HyrCombatHitbox;

typedef struct HyrMoveDef {
    uint32_t move_id;
    uint32_t command_mask;
    uint32_t class_mask;
    uint32_t cancel_mask;
    uint16_t total_frames;
    uint16_t startup_frames;
    uint16_t active_first;
    uint16_t active_end;
    uint16_t recovery_end;
    uint16_t hitstun_frames;
    uint16_t blockstun_frames;
    uint16_t hitstop_frames;
    uint16_t priority;
    uint32_t damage;
    int32_t pushback_q16;
    uint8_t flags;
    uint8_t hitbox_count;
    uint8_t reserved[2];
    HyrCombatHitbox hitboxes[HYR_COMBAT_MAX_HITBOXES];
} HyrMoveDef;

typedef struct HyrCombatHurtbox {
    int32_t offset_x;
    int32_t offset_y;
    int32_t half_width;
    int32_t half_height;
    uint8_t enabled;
    uint8_t reserved[3];
} HyrCombatHurtbox;

typedef struct HyrFighter {
    uint32_t fighter_id;
    uint32_t team_id;
    int32_t x_q16;
    int32_t y_q16;
    int32_t push_half_width_q16;
    uint32_t health;
    uint32_t max_health;
    uint32_t meter;
    uint32_t current_move_id;
    uint32_t current_move_class;
    uint32_t hit_targets_mask;
    uint16_t move_frame;
    uint16_t state_ticks;
    uint16_t hitstun_remaining;
    uint16_t blockstun_remaining;
    uint16_t hitstop_remaining;
    uint8_t state;
    uint8_t facing_right;
    uint8_t hurtbox_count;
    uint8_t guarding;
    HyrCombatHurtbox hurtboxes[HYR_COMBAT_MAX_HURTBOXES];
} HyrFighter;

typedef struct HyrCombatEvent {
    uint64_t tick;
    uint32_t attacker_id;
    uint32_t defender_id;
    uint32_t move_id;
    uint32_t damage;
    uint16_t duration;
    uint8_t kind;
    uint8_t flags;
} HyrCombatEvent;

typedef struct HyrCombatWorld {
    HyrMoveDef moves[HYR_COMBAT_MAX_MOVES];
    HyrFighter fighters[HYR_COMBAT_MAX_FIGHTERS];
    uint64_t tick;
    uint32_t move_count;
    uint32_t fighter_count;
    uint32_t block_action_bit;
    uint8_t initialized;
    uint8_t reserved[3];
} HyrCombatWorld;

HyrCombatStatus hyr_combat_init(HyrCombatWorld *world, uint32_t block_action_bit);
HyrCombatStatus hyr_combat_register_move(HyrCombatWorld *world, HyrMoveDef move);
HyrCombatStatus hyr_combat_add_fighter(
    HyrCombatWorld *world, uint32_t fighter_id, uint32_t team_id,
    int32_t x_q16, int32_t y_q16, int facing_right, uint32_t health,
    int32_t push_half_width_q16);
HyrCombatStatus hyr_combat_set_hurtbox(
    HyrCombatWorld *world, uint32_t fighter_id, uint32_t index,
    HyrCombatHurtbox hurtbox);
HyrCombatStatus hyr_combat_set_guarding(
    HyrCombatWorld *world, uint32_t fighter_id, int guarding);
HyrCombatStatus hyr_combat_start_move(
    HyrCombatWorld *world, uint32_t fighter_id, uint32_t move_id);
HyrCombatStatus hyr_combat_tick(
    HyrCombatWorld *world, const HyrInputFrame *inputs, size_t input_count,
    HyrCombatEvent *events, size_t event_capacity, size_t *required_events);
HyrCombatStatus hyr_combat_get_fighter(
    const HyrCombatWorld *world, uint32_t fighter_id, HyrFighter *out_fighter);

#ifdef __cplusplus
}
#endif
#endif
