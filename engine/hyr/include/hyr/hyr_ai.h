#ifndef HYR_AI_H
#define HYR_AI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_AI_MAX_ACTIONS 32u
#define HYR_AI_MAX_FEATURES 8u
#define HYR_AI_SCORE_SCALE 65535u

typedef enum HyrAIStatus {
    HYR_AI_OK = 0,
    HYR_AI_INVALID,
    HYR_AI_CAPACITY,
    HYR_AI_NO_ACTION,
    HYR_AI_BUFFER_SMALL
} HyrAIStatus;

typedef enum HyrAICurve {
    HYR_AI_CURVE_LINEAR = 0,
    HYR_AI_CURVE_INVERT = 1,
    HYR_AI_CURVE_BAND = 2,
    HYR_AI_CURVE_STEP = 3
} HyrAICurve;

typedef struct HyrAIFeatureTerm {
    uint8_t feature_index;
    uint8_t curve;
    uint16_t reserved;
    int32_t weight_q16;
    uint16_t lower;
    uint16_t upper;
} HyrAIFeatureTerm;

typedef struct HyrAIAction {
    uint32_t action_id;
    uint32_t command_mask;
    uint32_t cooldown_ticks;
    uint16_t min_score;
    uint8_t priority;
    uint8_t term_count;
    HyrAIFeatureTerm terms[HYR_AI_MAX_FEATURES];
} HyrAIAction;

typedef struct HyrAIContext {
    uint64_t tick;
    uint64_t random_state;
    uint64_t last_action_tick;
    uint32_t last_action_id;
    uint16_t features[HYR_AI_MAX_FEATURES];
} HyrAIContext;

typedef struct HyrAIScore {
    uint32_t action_id;
    uint32_t command_mask;
    int64_t score_q16;
    uint16_t score_normalized;
    uint8_t priority;
    uint8_t available;
} HyrAIScore;

typedef struct HyrAIPlanner {
    HyrAIAction actions[HYR_AI_MAX_ACTIONS];
    uint32_t action_count;
    uint8_t initialized;
    uint8_t reserved[3];
} HyrAIPlanner;

HyrAIStatus hyr_ai_init(HyrAIPlanner *planner);
HyrAIStatus hyr_ai_register_action(HyrAIPlanner *planner, HyrAIAction action);
HyrAIStatus hyr_ai_set_feature(HyrAIContext *context, uint32_t feature, uint16_t value);
HyrAIStatus hyr_ai_context_init(HyrAIContext *context, uint64_t seed);
HyrAIStatus hyr_ai_evaluate(
    const HyrAIPlanner *planner, const HyrAIContext *context,
    HyrAIScore *scores, size_t capacity, size_t *required);
HyrAIStatus hyr_ai_choose(
    const HyrAIPlanner *planner, HyrAIContext *context,
    uint32_t *out_action_id, uint32_t *out_command_mask);
HyrAIStatus hyr_ai_record_action(
    HyrAIContext *context, uint32_t action_id, uint64_t tick);

#ifdef __cplusplus
}
#endif
#endif
