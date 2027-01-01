#include <hyr/hyr_grid_turn.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

static HyrGridTurnStateV1 initial_state(void)
{
    HyrGridTurnStateV1 state;
    memset(&state, 0, sizeof(state));
    state.struct_size = (uint32_t)sizeof(state);
    state.abi_version = HYR_GRID_TURN_ABI_V1;
    state.session_id = 42U;
    state.turn_index = 7U;
    state.state_hash = UINT64_C(0xC0A4F004);
    state.width = 5U;
    state.height = 5U;
    state.side_to_move = 1U;
    state.player_move_limit = 4U;
    return state;
}

int main(void)
{
    HyrGridTurnStateV1 state = initial_state();
    HyrGridTurnMoveV1 move;
    memset(&move, 0, sizeof(move));
    move.struct_size = (uint32_t)sizeof(move);
    move.abi_version = HYR_GRID_TURN_ABI_V1;
    move.turn_index = 7U;
    move.expected_state_hash = state.state_hash;
    move.from_square = 7U;
    move.to_square = 9U;
    move.side = 1U;
    move.piece_kind = 2U;

    assert(hyr_grid_turn_state_validate_v1(&state) == HYR_OK);
    assert(hyr_grid_turn_move_validate_v1(&state, &move) == HYR_OK);

    move.turn_index = 6U;
    assert(hyr_grid_turn_move_validate_v1(&state, &move) == HYR_STALE);
    move.turn_index = 7U;
    move.expected_state_hash ^= 1U;
    assert(hyr_grid_turn_move_validate_v1(&state, &move) == HYR_STALE);
    move.expected_state_hash = state.state_hash;

    move.side = 2U;
    assert(hyr_grid_turn_move_validate_v1(&state, &move) == HYR_INVALID);
    move.side = 1U;
    move.to_square = 25U;
    assert(hyr_grid_turn_move_validate_v1(&state, &move) == HYR_INVALID);
    move.to_square = move.from_square;
    assert(hyr_grid_turn_move_validate_v1(&state, &move) == HYR_INVALID);
    move.to_square = 9U;

    state.terminal_result = HYR_GRID_TURN_TERMINAL_SIDE_A;
    assert(hyr_grid_turn_move_validate_v1(&state, &move) == HYR_BUSY);
    state.terminal_result = HYR_GRID_TURN_TERMINAL_NONE;
    state.width = 0U;
    assert(hyr_grid_turn_state_validate_v1(&state) == HYR_INVALID);

    puts("hyr-grid-turn-contract:PASS");
    return 0;
}
