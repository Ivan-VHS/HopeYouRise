#include "hyr/hyr_ope_n.h"

#include <string.h>

HyrOpeNStatus hyr_ope_n_init(HyrOpeN *pipeline) {
    if (pipeline == NULL) return HYR_OPE_N_INVALID;
    memset(pipeline, 0, sizeof(*pipeline));
    if (hyr_system_plan_init(&pipeline->plan) != HYR_SYSTEM_OK) {
        return HYR_OPE_N_INVALID;
    }
    pipeline->initialized = 1u;
    return HYR_OPE_N_OK;
}

HyrOpeNStatus hyr_ope_n_register(HyrOpeN *pipeline, HyrSystemDesc system) {
    if (pipeline == NULL || pipeline->initialized != 1u || pipeline->built != 0u) {
        return HYR_OPE_N_INVALID;
    }
    const HyrSystemStatus status = hyr_system_register(&pipeline->plan, system);
    if (status == HYR_SYSTEM_OK) return HYR_OPE_N_OK;
    if (status == HYR_SYSTEM_CAPACITY) return HYR_OPE_N_CAPACITY;
    if (status == HYR_SYSTEM_NOT_FOUND) return HYR_OPE_N_NOT_FOUND;
    if (status == HYR_SYSTEM_CYCLE) return HYR_OPE_N_CYCLE;
    return HYR_OPE_N_INVALID;
}

HyrOpeNStatus hyr_ope_n_build(HyrOpeN *pipeline) {
    if (pipeline == NULL || pipeline->initialized != 1u || pipeline->built != 0u) {
        return HYR_OPE_N_INVALID;
    }
    const HyrSystemStatus status = hyr_system_plan_build(&pipeline->plan);
    if (status == HYR_SYSTEM_OK) {
        pipeline->built = 1u;
        return HYR_OPE_N_OK;
    }
    if (status == HYR_SYSTEM_CYCLE) return HYR_OPE_N_CYCLE;
    if (status == HYR_SYSTEM_NOT_FOUND) return HYR_OPE_N_NOT_FOUND;
    if (status == HYR_SYSTEM_CAPACITY) return HYR_OPE_N_CAPACITY;
    return HYR_OPE_N_INVALID;
}

HyrOpeNStatus hyr_ope_n_run(
    HyrOpeN *pipeline, uint64_t tick, HyrOpeNReport *report) {
    if (pipeline == NULL || pipeline->initialized != 1u || report == NULL) {
        return HYR_OPE_N_INVALID;
    }
    if (pipeline->built == 0u) return HYR_OPE_N_NOT_BUILT;
    if (pipeline->has_run != 0u && tick <= pipeline->last_tick) {
        return HYR_OPE_N_TICK_ORDER;
    }
    HyrSystemRunReport staged;
    pipeline->last_tick = tick;
    pipeline->has_run = 1u;
    const HyrSystemStatus status = hyr_system_plan_run(&pipeline->plan, tick, &staged);
    report->tick = tick;
    report->systems = staged;
    if (status != HYR_SYSTEM_OK) return HYR_OPE_N_PIPELINE_FAILED;
    return HYR_OPE_N_OK;
}

HyrOpeNStatus hyr_ope_n_get(
    const HyrOpeN *pipeline, uint32_t order_index,
    HyrSystemDesc *out_system, uint32_t *out_batch) {
    if (pipeline == NULL || pipeline->initialized != 1u ||
        out_system == NULL || out_batch == NULL) return HYR_OPE_N_INVALID;
    if (pipeline->built == 0u) return HYR_OPE_N_NOT_BUILT;
    if (order_index >= pipeline->plan.system_count) return HYR_OPE_N_NOT_FOUND;
    const HyrSystemStatus status = hyr_system_plan_get(
        &pipeline->plan, order_index, out_system, out_batch);
    if (status == HYR_SYSTEM_OK) return HYR_OPE_N_OK;
    if (status == HYR_SYSTEM_NOT_FOUND) return HYR_OPE_N_NOT_FOUND;
    return HYR_OPE_N_INVALID;
}
