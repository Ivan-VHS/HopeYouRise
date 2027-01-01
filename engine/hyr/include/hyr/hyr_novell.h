#ifndef HYR_NOVELL_H
#define HYR_NOVELL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_NOVELL_MAX_NODES 64u
#define HYR_NOVELL_MAX_CHOICES 4u

typedef enum HyrNovellStatus {
    HYR_NOVELL_OK = 0,
    HYR_NOVELL_INVALID,
    HYR_NOVELL_NOT_FOUND,
    HYR_NOVELL_LOCKED,
    HYR_NOVELL_TERMINAL,
    HYR_NOVELL_BUFFER_SMALL
} HyrNovellStatus;

/* Text, localization and authored story content stay in the consuming game.
 * HYR stores only stable IDs, branch predicates and deterministic flag changes. */
typedef struct HyrNovellChoice {
    uint32_t choice_id;
    uint32_t target_node_id;
    uint64_t required_flags;
    uint64_t forbidden_flags;
    uint64_t set_flags;
    uint64_t clear_flags;
} HyrNovellChoice;

typedef struct HyrNovellNode {
    uint32_t node_id;
    uint8_t choice_count;
    uint8_t terminal;
    uint16_t reserved;
    HyrNovellChoice choices[HYR_NOVELL_MAX_CHOICES];
} HyrNovellNode;

typedef struct HyrNovellGraph {
    const HyrNovellNode *nodes;
    size_t node_count;
    uint32_t start_node_id;
} HyrNovellGraph;

typedef struct HyrNovellState {
    uint64_t flags;
    uint64_t transitions;
    uint32_t current_node_id;
    uint32_t previous_node_id;
    uint8_t initialized;
    uint8_t ended;
    uint8_t reserved[6];
} HyrNovellState;

HyrNovellStatus hyr_novell_validate(const HyrNovellGraph *graph);
HyrNovellStatus hyr_novell_start(
    const HyrNovellGraph *graph, uint64_t initial_flags, HyrNovellState *state);
HyrNovellStatus hyr_novell_available_choices(
    const HyrNovellGraph *graph, const HyrNovellState *state,
    uint32_t *choice_ids, size_t capacity, size_t *required);
HyrNovellStatus hyr_novell_choose(
    const HyrNovellGraph *graph, HyrNovellState *state, uint32_t choice_id);

#ifdef __cplusplus
}
#endif
#endif
