#include <hyr/hyr_grid_turn.h>

#include <stddef.h>

static int bytes_are_zero(const uint8_t *bytes, size_t count)
{
    size_t index;
    for (index = 0U; index < count; ++index) {
        if (bytes[index] != 0U) return 0;
    }
    return 1;
}

HyrStatus hyr_grid_turn_state_validate_v1(const HyrGridTurnStateV1 *state)
{
    if (state == NULL || state->struct_size != (uint32_t)sizeof(*state) ||
        state->abi_version != HYR_GRID_TURN_ABI_V1 || state->session_id == 0U ||
        state->width == 0U || state->width > HYR_GRID_TURN_MAX_SIDE ||
        state->height == 0U || state->height > HYR_GRID_TURN_MAX_SIDE ||
        (state->side_to_move != 1U && state->side_to_move != 2U) ||
        state->player_move_limit == 0U || state->player_move_limit > 64U ||
        state->player_moves > state->player_move_limit ||
        state->terminal_result > HYR_GRID_TURN_TERMINAL_DRAW ||
        !bytes_are_zero(state->reserved, sizeof(state->reserved))) {
        return HYR_INVALID;
    }
    return HYR_OK;
}

HyrStatus hyr_grid_turn_move_validate_v1(
    const HyrGridTurnStateV1 *state,
    const HyrGridTurnMoveV1 *move)
{
    HyrStatus status = hyr_grid_turn_state_validate_v1(state);
    if (status != HYR_OK) return status;
    if (move == NULL || move->struct_size != (uint32_t)sizeof(*move) ||
        move->abi_version != HYR_GRID_TURN_ABI_V1 ||
        (move->side != 1U && move->side != 2U) ||
        (move->piece_kind != 1U && move->piece_kind != 2U) ||
        !bytes_are_zero(move->reserved, sizeof(move->reserved))) {
        return HYR_INVALID;
    }
    if (state->terminal_result != HYR_GRID_TURN_TERMINAL_NONE) return HYR_BUSY;
    if (move->turn_index != state->turn_index ||
        move->expected_state_hash != state->state_hash) {
        return HYR_STALE;
    }
    if (move->side != state->side_to_move) return HYR_INVALID;
    if (move->from_square >= (uint8_t)(state->width * state->height) ||
        move->to_square >= (uint8_t)(state->width * state->height) ||
        move->from_square == move->to_square) {
        return HYR_INVALID;
    }
    return HYR_OK;
}
