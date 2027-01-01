#include "hyr/hyr_ai.h"

#include <limits.h>
#include <string.h>

static int planner_valid(const HyrAIPlanner *planner) {
    return planner != NULL && planner->initialized == 1u;
}

static uint64_t pcg32_next(uint64_t *state) {
    const uint64_t old = *state;
    *state = old * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
    const uint32_t shifted = (uint32_t)(((old >> 18u) ^ old) >> 27u);
    const uint32_t rotation = (uint32_t)(old >> 59u);
    const uint32_t value = (shifted >> rotation) | (shifted << ((0u - rotation) & 31u));
    return value;
}

HyrAIStatus hyr_ai_init(HyrAIPlanner *planner) {
    if (planner == NULL) return HYR_AI_INVALID;
    memset(planner, 0, sizeof(*planner));
    planner->initialized = 1u;
    return HYR_AI_OK;
}

static int action_valid(const HyrAIAction *action) {
    if (action == NULL || action->action_id == 0u || action->command_mask == 0u ||
        action->term_count == 0u || action->term_count > HYR_AI_MAX_FEATURES) return 0;
    for (uint32_t i = 0u; i < action->term_count; ++i) {
        const HyrAIFeatureTerm *term = &action->terms[i];
        if (term->feature_index >= HYR_AI_MAX_FEATURES ||
            term->curve > HYR_AI_CURVE_STEP || term->weight_q16 < 0 ||
            term->reserved != 0u || term->lower > term->upper) return 0;
    }
    return 1;
}

HyrAIStatus hyr_ai_register_action(HyrAIPlanner *planner, HyrAIAction action) {
    if (!planner_valid(planner) || !action_valid(&action)) return HYR_AI_INVALID;
    for (uint32_t i = 0u; i < planner->action_count; ++i) {
        if (planner->actions[i].action_id == action.action_id) return HYR_AI_INVALID;
    }
    if (planner->action_count >= HYR_AI_MAX_ACTIONS) return HYR_AI_CAPACITY;
    planner->actions[planner->action_count++] = action;
    return HYR_AI_OK;
}

HyrAIStatus hyr_ai_context_init(HyrAIContext *context, uint64_t seed) {
    if (context == NULL) return HYR_AI_INVALID;
    memset(context, 0, sizeof(*context));
    context->random_state = seed == 0u ? UINT64_C(0x853c49e6748fea9b) : seed;
    return HYR_AI_OK;
}

HyrAIStatus hyr_ai_set_feature(HyrAIContext *context, uint32_t feature, uint16_t value) {
    if (context == NULL || feature >= HYR_AI_MAX_FEATURES) return HYR_AI_INVALID;
    context->features[feature] = value;
    return HYR_AI_OK;
}

static uint32_t curve_value(const HyrAIFeatureTerm *term, uint16_t feature) {
    const uint32_t value = feature;
    switch ((HyrAICurve)term->curve) {
        case HYR_AI_CURVE_LINEAR:
            return value;
        case HYR_AI_CURVE_INVERT:
            return HYR_AI_SCORE_SCALE - value;
        case HYR_AI_CURVE_BAND:
            if (value < term->lower || value > term->upper) return 0u;
            if (term->upper == term->lower) return HYR_AI_SCORE_SCALE;
            {
                const uint32_t low_distance = value - term->lower;
                const uint32_t high_distance = term->upper - value;
                const uint32_t edge = low_distance < high_distance ? low_distance : high_distance;
                const uint32_t width = (uint32_t)term->upper - term->lower;
                return width == 0u ? HYR_AI_SCORE_SCALE :
                    (uint32_t)(((uint64_t)edge * 2u * HYR_AI_SCORE_SCALE) / width);
            }
        case HYR_AI_CURVE_STEP:
            return value >= term->lower && value <= term->upper
                ? HYR_AI_SCORE_SCALE : 0u;
        default:
            return 0u;
    }
}

static int64_t score_action(const HyrAIAction *action, const HyrAIContext *context) {
    int64_t score = 0;
    for (uint32_t i = 0u; i < action->term_count; ++i) {
        const HyrAIFeatureTerm *term = &action->terms[i];
        const uint32_t value = curve_value(term, context->features[term->feature_index]);
        const int64_t weighted = ((int64_t)value * term->weight_q16) / HYR_AI_SCORE_SCALE;
        if (weighted > 0 && score > INT64_MAX - weighted) return INT64_MAX;
        score += weighted;
    }
    return score;
}

static uint16_t normalize_score(int64_t value) {
    if (value <= 0) return 0u;
    const int64_t q16_max = (int64_t)UINT16_MAX * INT64_C(65536);
    if (value >= q16_max) return UINT16_MAX;
    return (uint16_t)(value / INT64_C(65536));
}

static int score_before(const HyrAIScore *left, const HyrAIScore *right) {
    if (left->available != right->available) return left->available > right->available;
    if (left->score_q16 != right->score_q16) return left->score_q16 > right->score_q16;
    if (left->priority != right->priority) return left->priority > right->priority;
    return left->action_id < right->action_id;
}

HyrAIStatus hyr_ai_evaluate(
    const HyrAIPlanner *planner, const HyrAIContext *context,
    HyrAIScore *scores, size_t capacity, size_t *required) {
    if (!planner_valid(planner) || context == NULL || required == NULL ||
        (scores == NULL && capacity != 0u)) return HYR_AI_INVALID;
    *required = planner->action_count;
    if (capacity < planner->action_count || (planner->action_count != 0u && scores == NULL)) {
        return HYR_AI_BUFFER_SMALL;
    }
    for (uint32_t i = 0u; i < planner->action_count; ++i) {
        const HyrAIAction *action = &planner->actions[i];
        uint8_t available = 1u;
        if (context->last_action_id == action->action_id &&
            context->tick >= context->last_action_tick &&
            context->tick - context->last_action_tick < action->cooldown_ticks) available = 0u;
        const int64_t score = score_action(action, context);
        const uint16_t normalized = normalize_score(score);
        if (normalized < action->min_score) available = 0u;
        scores[i] = (HyrAIScore){
            action->action_id,
            action->command_mask,
            score,
            normalized,
            action->priority,
            available
        };
    }
    for (uint32_t i = 1u; i < planner->action_count; ++i) {
        const HyrAIScore value = scores[i];
        uint32_t position = i;
        while (position > 0u && score_before(&value, &scores[position - 1u])) {
            scores[position] = scores[position - 1u];
            --position;
        }
        scores[position] = value;
    }
    return HYR_AI_OK;
}

HyrAIStatus hyr_ai_choose(
    const HyrAIPlanner *planner, HyrAIContext *context,
    uint32_t *out_action_id, uint32_t *out_command_mask) {
    if (!planner_valid(planner) || context == NULL ||
        out_action_id == NULL || out_command_mask == NULL) return HYR_AI_INVALID;
    HyrAIScore scores[HYR_AI_MAX_ACTIONS];
    size_t count = 0u;
    const HyrAIStatus status = hyr_ai_evaluate(
        planner, context, scores, HYR_AI_MAX_ACTIONS, &count);
    if (status != HYR_AI_OK) return status;
    if (count == 0u) return HYR_AI_NO_ACTION;
    size_t tie_count = 0u;
    for (size_t i = 0u; i < count; ++i) {
        if (scores[i].available == 0u || scores[i].score_normalized < 1u) break;
        if (scores[i].score_q16 != scores[0].score_q16 ||
            scores[i].priority != scores[0].priority) break;
        ++tie_count;
    }
    if (scores[0].available == 0u || scores[0].score_normalized == 0u) return HYR_AI_NO_ACTION;
    uint32_t selected = 0u;
    if (tie_count > 1u) {
        selected = (uint32_t)(pcg32_next(&context->random_state) % tie_count);
    }
    *out_action_id = scores[selected].action_id;
    *out_command_mask = scores[selected].command_mask;
    return HYR_AI_OK;
}

HyrAIStatus hyr_ai_record_action(
    HyrAIContext *context, uint32_t action_id, uint64_t tick) {
    if (context == NULL || action_id == 0u || tick < context->tick) return HYR_AI_INVALID;
    context->last_action_id = action_id;
    context->last_action_tick = tick;
    context->tick = tick;
    return HYR_AI_OK;
}
