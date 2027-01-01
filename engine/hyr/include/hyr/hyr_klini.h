#ifndef HYR_KLINI_H
#define HYR_KLINI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_KLINI_MAX_CANDIDATES 64u

typedef enum HyrKliniStatus {
    HYR_KLINI_OK = 0,
    HYR_KLINI_INVALID,
    HYR_KLINI_NOT_FOUND,
    HYR_KLINI_BUFFER_SMALL
} HyrKliniStatus;

typedef struct HyrKliniCandidate {
    uint32_t entity_index;
    uint32_t entity_generation;
    uint32_t interaction_id;
    uint32_t action_mask;
    uint32_t flags;
    int32_t priority;
    uint64_t distance_squared;
} HyrKliniCandidate;

typedef struct HyrKliniQuery {
    uint32_t allowed_action_mask;
    uint32_t required_flags;
    uint32_t forbidden_flags;
    uint64_t maximum_distance_squared;
} HyrKliniQuery;

typedef struct HyrKliniResult {
    uint32_t entity_index;
    uint32_t entity_generation;
    uint32_t interaction_id;
    int32_t priority;
    uint64_t distance_squared;
} HyrKliniResult;

/* Resolves one candidate without mutating world state. Ties are stable:
 * priority desc, distance asc, entity slot, generation, interaction ID. */
HyrKliniStatus hyr_klini_select(
    const HyrKliniQuery *query, const HyrKliniCandidate *candidates,
    size_t candidate_count, HyrKliniResult *out_result);

#ifdef __cplusplus
}
#endif
#endif
