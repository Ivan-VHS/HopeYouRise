#include "hyr/hyr_system_graph.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static int add_tick(void *user, uint64_t tick)
{
    uint64_t *value = (uint64_t *)user;
    *value += tick;
    return 0;
}

static int fail_callback(void *user, uint64_t tick)
{
    (void)user;
    (void)tick;
    return -1;
}

typedef struct ExecutorState {
    uint32_t batches;
    uint32_t seen;
    uint8_t fail;
} ExecutorState;

static int reverse_executor(
    void *user, const HyrSystemTask *tasks, size_t task_count, size_t *failed_task_index)
{
    ExecutorState *state = (ExecutorState *)user;
    ++state->batches;
    if (state->fail != 0u) {
        *failed_task_index = task_count > 1u ? 1u : 0u;
        return -1;
    }
    for (size_t i = task_count; i > 0u; --i) {
        const HyrSystemTask *task = &tasks[i - 1u];
        if (task->callback(task->user, task->tick) != 0) {
            *failed_task_index = i - 1u;
            return -1;
        }
        ++state->seen;
    }
    *failed_task_index = SIZE_MAX;
    return 0;
}

int main(void)
{
    HyrSystemPlan plan;
    HyrSystemRunReport report;
    ExecutorState executor_state = {0u, 0u, 0u};
    uint64_t first = 0u;
    uint64_t independent = 0u;
    uint64_t dependent = 0u;
    HyrSystemDesc system_a = {1u, 0u, 1u, {0u}, add_tick, &first,
        HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u};
    HyrSystemDesc system_b = {2u, 0u, 2u, {0u}, add_tick, &independent,
        HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u};
    HyrSystemDesc system_c = {3u, 1u, 0u, {0u}, add_tick, &dependent,
        HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u};

    assert(hyr_system_plan_init(&plan) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, system_a) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, system_b) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, system_c) == HYR_SYSTEM_OK);
    assert(hyr_system_plan_build(&plan) == HYR_SYSTEM_OK);
    assert(plan.batch_count == 2u);
    assert(hyr_system_plan_dispatch(&plan, 9u, reverse_executor,
        &executor_state, &report) == HYR_SYSTEM_OK);
    assert(executor_state.batches == 2u && executor_state.seen == 3u);
    assert(report.completed == 3u && report.batches_completed == 2u);
    assert(first == 9u && independent == 9u && dependent == 9u);

    executor_state = (ExecutorState){0u, 0u, 1u};
    assert(hyr_system_plan_dispatch(&plan, 10u, reverse_executor,
        &executor_state, &report) == HYR_SYSTEM_CALLBACK_FAILED);
    assert(report.failed_system_id == 2u);
    assert(report.completed == 0u && report.batches_completed == 0u);

    system_a.callback = fail_callback;
    assert(hyr_system_plan_init(&plan) == HYR_SYSTEM_OK);
    assert(hyr_system_register(&plan, system_a) == HYR_SYSTEM_OK);
    assert(hyr_system_plan_build(&plan) == HYR_SYSTEM_OK);
    assert(hyr_system_plan_run(&plan, 1u, &report) == HYR_SYSTEM_CALLBACK_FAILED);
    assert(report.failed_system_id == 1u);
    puts("HYR system dispatch tests: PASS");
    return 0;
}
