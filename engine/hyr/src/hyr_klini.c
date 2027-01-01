#include "hyr/hyr_klini.h"

static int candidate_better(
    const HyrKliniCandidate *candidate, const HyrKliniCandidate *current) {
    if (candidate->priority != current->priority) {
        return candidate->priority > current->priority;
    }
    if (candidate->distance_squared != current->distance_squared) {
        return candidate->distance_squared < current->distance_squared;
    }
    if (candidate->entity_index != current->entity_index) {
        return candidate->entity_index < current->entity_index;
    }
    if (candidate->entity_generation != current->entity_generation) {
        return candidate->entity_generation < current->entity_generation;
    }
    return candidate->interaction_id < current->interaction_id;
}

HyrKliniStatus hyr_klini_select(
    const HyrKliniQuery *query, const HyrKliniCandidate *candidates,
    size_t candidate_count, HyrKliniResult *out_result) {
    if (query == NULL || out_result == NULL ||
        (candidates == NULL && candidate_count != 0u) ||
        candidate_count > HYR_KLINI_MAX_CANDIDATES ||
        query->allowed_action_mask == 0u ||
        (query->required_flags & query->forbidden_flags) != 0u) {
        return HYR_KLINI_INVALID;
    }

    const HyrKliniCandidate *best = NULL;
    for (size_t i = 0u; i < candidate_count; ++i) {
        const HyrKliniCandidate *candidate = &candidates[i];
        if (candidate->entity_generation == 0u ||
            candidate->interaction_id == 0u || candidate->action_mask == 0u) {
            return HYR_KLINI_INVALID;
        }
        if ((candidate->action_mask & query->allowed_action_mask) == 0u ||
            (candidate->flags & query->required_flags) != query->required_flags ||
            (candidate->flags & query->forbidden_flags) != 0u ||
            candidate->distance_squared > query->maximum_distance_squared) {
            continue;
        }
        if (best == NULL || candidate_better(candidate, best)) best = candidate;
    }

    if (best == NULL) return HYR_KLINI_NOT_FOUND;
    out_result->entity_index = best->entity_index;
    out_result->entity_generation = best->entity_generation;
    out_result->interaction_id = best->interaction_id;
    out_result->priority = best->priority;
    out_result->distance_squared = best->distance_squared;
    return HYR_KLINI_OK;
}
