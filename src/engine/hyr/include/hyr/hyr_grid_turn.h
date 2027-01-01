#ifndef HYR_GRID_TURN_H
#define HYR_GRID_TURN_H

#include <hyr/hyr.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_GRID_TURN_ABI_V1 1u
#define HYR_GRID_TURN_MAX_SIDE 8u
#define HYR_GRID_TURN_TERMINAL_NONE 0u
#define HYR_GRID_TURN_TERMINAL_SIDE_A 1u
#define HYR_GRID_TURN_TERMINAL_SIDE_B 2u
#define HYR_GRID_TURN_TERMINAL_DRAW 3u

/* Renderer- and rules-neutral envelope for deterministic turn-based grid games.
 * The game owns piece legality; HYR validates identity, dimensions, sequence,
 * state hash and bounded coordinates before dispatching a command. */
typedef struct HyrGridTurnStateV1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint64_t session_id;
    uint64_t turn_index;
    uint64_t state_hash;
    uint8_t width;
    uint8_t height;
    uint8_t side_to_move;
    uint8_t player_moves;
    uint8_t player_move_limit;
    uint8_t terminal_result;
    uint8_t reserved[2];
} HyrGridTurnStateV1;

typedef struct HyrGridTurnMoveV1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint64_t turn_index;
    uint64_t expected_state_hash;
    uint8_t from_square;
    uint8_t to_square;
    uint8_t side;
    uint8_t piece_kind;
    uint8_t reserved[4];
} HyrGridTurnMoveV1;

HyrStatus hyr_grid_turn_state_validate_v1(const HyrGridTurnStateV1 *state);
HyrStatus hyr_grid_turn_move_validate_v1(
    const HyrGridTurnStateV1 *state,
    const HyrGridTurnMoveV1 *move);

#ifdef __cplusplus
}
#endif

#endif
