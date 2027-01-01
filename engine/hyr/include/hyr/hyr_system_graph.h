#ifndef HYR_SYSTEM_GRAPH_H
#define HYR_SYSTEM_GRAPH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_SYSTEM_MAX_NODES 64u
#define HYR_SYSTEM_MAX_DEPENDENCIES 8u

typedef enum HyrSystemStatus {
    HYR_SYSTEM_OK = 0,
    HYR_SYSTEM_INVALID,
    HYR_SYSTEM_CAPACITY,
    HYR_SYSTEM_NOT_FOUND,
    HYR_SYSTEM_CYCLE,
    HYR_SYSTEM_CALLBACK_FAILED
} HyrSystemStatus;

typedef enum HyrSystemPhase {
    HYR_SYSTEM_PHASE_INPUT = 0,
    HYR_SYSTEM_PHASE_PRE_SIMULATION,
    HYR_SYSTEM_PHASE_SIMULATION,
    HYR_SYSTEM_PHASE_PHYSICS,
    HYR_SYSTEM_PHASE_GAMEPLAY,
    HYR_SYSTEM_PHASE_PRESENTATION,
    HYR_SYSTEM_PHASE_RENDER
} HyrSystemPhase;

typedef int (*HyrSystemCallback)(void *user, uint64_t tick);

typedef struct HyrSystemDesc {
    uint32_t system_id;
    uint64_t read_resources;
    uint64_t write_resources;
    uint32_t after[HYR_SYSTEM_MAX_DEPENDENCIES];
    HyrSystemCallback callback;
    void *user;
    uint8_t phase;
    uint8_t dependency_count;
    uint16_t reserved;
} HyrSystemDesc;

typedef struct HyrSystemTask {
    uint32_t system_id;
    HyrSystemCallback callback;
    void *user;
    uint64_t tick;
} HyrSystemTask;

/* The host executor may run a conflict-free batch concurrently. It must join
 * all submitted work before returning and report the lowest failed task index.
 * Set failed_task_index to SIZE_MAX on success. */
typedef int (*HyrSystemBatchExecutor)(
    void *user, const HyrSystemTask *tasks, size_t task_count,
    size_t *failed_task_index);

typedef struct HyrSystemPlanEntry {
    uint8_t system_index;
    uint8_t batch;
    uint16_t reserved;
} HyrSystemPlanEntry;

typedef struct HyrSystemPlan {
    HyrSystemDesc systems[HYR_SYSTEM_MAX_NODES];
    HyrSystemPlanEntry order[HYR_SYSTEM_MAX_NODES];
    uint32_t system_count;
    uint32_t batch_count;
    uint8_t built;
    uint8_t initialized;
    uint8_t reserved[2];
} HyrSystemPlan;

typedef struct HyrSystemRunReport {
    uint32_t completed;
    uint32_t failed_system_id;
    uint32_t batches_completed;
} HyrSystemRunReport;

HyrSystemStatus hyr_system_plan_init(HyrSystemPlan *plan);
HyrSystemStatus hyr_system_register(HyrSystemPlan *plan, HyrSystemDesc system);
HyrSystemStatus hyr_system_plan_build(HyrSystemPlan *plan);
HyrSystemStatus hyr_system_plan_run(
    const HyrSystemPlan *plan, uint64_t tick, HyrSystemRunReport *report);
HyrSystemStatus hyr_system_plan_dispatch(
    const HyrSystemPlan *plan, uint64_t tick,
    HyrSystemBatchExecutor executor, void *executor_user,
    HyrSystemRunReport *report);
HyrSystemStatus hyr_system_plan_get(
    const HyrSystemPlan *plan, uint32_t order_index,
    HyrSystemDesc *out_system, uint32_t *out_batch);

#ifdef __cplusplus
}
#endif
#endif
