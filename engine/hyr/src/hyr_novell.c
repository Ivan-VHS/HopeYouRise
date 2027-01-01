#include "hyr/hyr_novell.h"

#include <string.h>

static const HyrNovellNode *find_node(
    const HyrNovellGraph *graph, uint32_t node_id) {
    for (size_t i = 0u; i < graph->node_count; ++i) {
        if (graph->nodes[i].node_id == node_id) return &graph->nodes[i];
    }
    return NULL;
}

HyrNovellStatus hyr_novell_validate(const HyrNovellGraph *graph) {
    if (graph == NULL || graph->nodes == NULL || graph->node_count == 0u ||
        graph->node_count > HYR_NOVELL_MAX_NODES || graph->start_node_id == 0u) {
        return HYR_NOVELL_INVALID;
    }
    if (find_node(graph, graph->start_node_id) == NULL) return HYR_NOVELL_NOT_FOUND;
    for (size_t i = 0u; i < graph->node_count; ++i) {
        const HyrNovellNode *node = &graph->nodes[i];
        if (node->node_id == 0u || node->choice_count > HYR_NOVELL_MAX_CHOICES ||
            node->terminal > 1u || node->reserved != 0u ||
            (node->terminal != 0u && node->choice_count != 0u) ||
            (node->terminal == 0u && node->choice_count == 0u)) {
            return HYR_NOVELL_INVALID;
        }
        for (size_t earlier = 0u; earlier < i; ++earlier) {
            if (graph->nodes[earlier].node_id == node->node_id) {
                return HYR_NOVELL_INVALID;
            }
        }
        for (uint32_t c = 0u; c < node->choice_count; ++c) {
            const HyrNovellChoice *choice = &node->choices[c];
            if (choice->choice_id == 0u || choice->target_node_id == 0u ||
                (choice->required_flags & choice->forbidden_flags) != 0u ||
                (choice->set_flags & choice->clear_flags) != 0u ||
                find_node(graph, choice->target_node_id) == NULL) {
                return HYR_NOVELL_INVALID;
            }
            for (uint32_t earlier = 0u; earlier < c; ++earlier) {
                if (node->choices[earlier].choice_id == choice->choice_id) {
                    return HYR_NOVELL_INVALID;
                }
            }
        }
    }
    return HYR_NOVELL_OK;
}

HyrNovellStatus hyr_novell_start(
    const HyrNovellGraph *graph, uint64_t initial_flags, HyrNovellState *state) {
    HyrNovellStatus status = hyr_novell_validate(graph);
    if (status != HYR_NOVELL_OK || state == NULL) {
        return status == HYR_NOVELL_OK ? HYR_NOVELL_INVALID : status;
    }
    memset(state, 0, sizeof(*state));
    state->flags = initial_flags;
    state->current_node_id = graph->start_node_id;
    state->initialized = 1u;
    state->ended = find_node(graph, graph->start_node_id)->terminal;
    return HYR_NOVELL_OK;
}

HyrNovellStatus hyr_novell_available_choices(
    const HyrNovellGraph *graph, const HyrNovellState *state,
    uint32_t *choice_ids, size_t capacity, size_t *required) {
    if (hyr_novell_validate(graph) != HYR_NOVELL_OK || state == NULL ||
        state->initialized != 1u || required == NULL ||
        (choice_ids == NULL && capacity != 0u)) return HYR_NOVELL_INVALID;
    if (state->ended != 0u) return HYR_NOVELL_TERMINAL;
    const HyrNovellNode *node = find_node(graph, state->current_node_id);
    if (node == NULL) return HYR_NOVELL_INVALID;

    size_t count = 0u;
    for (uint32_t i = 0u; i < node->choice_count; ++i) {
        const HyrNovellChoice *choice = &node->choices[i];
        if ((state->flags & choice->required_flags) == choice->required_flags &&
            (state->flags & choice->forbidden_flags) == 0u) {
            ++count;
        }
    }
    *required = count;
    if (count > capacity || (count != 0u && choice_ids == NULL)) {
        return HYR_NOVELL_BUFFER_SMALL;
    }
    if (count == 0u) return HYR_NOVELL_LOCKED;

    size_t written = 0u;
    for (uint32_t i = 0u; i < node->choice_count; ++i) {
        const HyrNovellChoice *choice = &node->choices[i];
        if ((state->flags & choice->required_flags) != choice->required_flags ||
            (state->flags & choice->forbidden_flags) != 0u) continue;
        choice_ids[written++] = choice->choice_id;
    }
    return HYR_NOVELL_OK;
}

HyrNovellStatus hyr_novell_choose(
    const HyrNovellGraph *graph, HyrNovellState *state, uint32_t choice_id) {
    if (hyr_novell_validate(graph) != HYR_NOVELL_OK || state == NULL ||
        state->initialized != 1u || choice_id == 0u) return HYR_NOVELL_INVALID;
    if (state->ended != 0u) return HYR_NOVELL_TERMINAL;
    if (state->transitions == UINT64_MAX) return HYR_NOVELL_INVALID;

    const HyrNovellNode *node = find_node(graph, state->current_node_id);
    if (node == NULL) return HYR_NOVELL_INVALID;
    for (uint32_t i = 0u; i < node->choice_count; ++i) {
        const HyrNovellChoice *choice = &node->choices[i];
        if (choice->choice_id != choice_id) continue;
        if ((state->flags & choice->required_flags) != choice->required_flags ||
            (state->flags & choice->forbidden_flags) != 0u) return HYR_NOVELL_LOCKED;
        state->flags &= ~choice->clear_flags;
        state->flags |= choice->set_flags;
        state->previous_node_id = state->current_node_id;
        state->current_node_id = choice->target_node_id;
        ++state->transitions;
        state->ended = find_node(graph, state->current_node_id)->terminal;
        return HYR_NOVELL_OK;
    }
    return HYR_NOVELL_NOT_FOUND;
}
