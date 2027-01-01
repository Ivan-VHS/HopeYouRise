#ifndef HYR_OPE_N_H
#define HYR_OPE_N_H

#include "hyr_system_graph.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum HyrOpeNStatus {
    HYR_OPE_N_OK = 0,
    HYR_OPE_N_INVALID,
    HYR_OPE_N_NOT_BUILT,
    HYR_OPE_N_TICK_ORDER,
    HYR_OPE_N_PIPELINE_FAILED,
    HYR_OPE_N_CAPACITY,
    HYR_OPE_N_CYCLE,
    HYR_OPE_N_NOT_FOUND
} HyrOpeNStatus;

typedef struct HyrOpeN {
    HyrSystemPlan plan;
    uint64_t last_tick;
    uint8_t initialized;
    uint8_t built;
    uint8_t has_run;
    uint8_t reserved[5];
} HyrOpeN;

typedef struct HyrOpeNReport {
    uint64_t tick;
    HyrSystemRunReport systems;
} HyrOpeNReport;

HyrOpeNStatus hyr_ope_n_init(HyrOpeN *pipeline);
HyrOpeNStatus hyr_ope_n_register(HyrOpeN *pipeline, HyrSystemDesc system);
HyrOpeNStatus hyr_ope_n_build(HyrOpeN *pipeline);
HyrOpeNStatus hyr_ope_n_run(
    HyrOpeN *pipeline, uint64_t tick, HyrOpeNReport *report);
HyrOpeNStatus hyr_ope_n_get(
    const HyrOpeN *pipeline, uint32_t order_index,
    HyrSystemDesc *out_system, uint32_t *out_batch);

#ifdef __cplusplus
}
#endif
#endif
