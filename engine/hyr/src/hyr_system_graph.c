#include "hyr/hyr_system_graph.h"

#include <string.h>

static int plan_valid(const HyrSystemPlan *plan) {
    return plan != NULL && plan->initialized == 1u && plan->system_count <= HYR_SYSTEM_MAX_NODES;
}

HyrSystemStatus hyr_system_plan_init(HyrSystemPlan *plan) {
    if (plan == NULL) return HYR_SYSTEM_INVALID;
    memset(plan, 0, sizeof(*plan));
    plan->initialized = 1u;
    return HYR_SYSTEM_OK;
}

HyrSystemStatus hyr_system_register(HyrSystemPlan *plan, HyrSystemDesc system) {
    if (!plan_valid(plan) || plan->built != 0u || system.system_id == 0u ||
        system.phase > HYR_SYSTEM_PHASE_RENDER ||
        system.dependency_count > HYR_SYSTEM_MAX_DEPENDENCIES ||
        system.reserved != 0u || system.callback == NULL) return HYR_SYSTEM_INVALID;
    for (uint32_t i = 0u; i < system.dependency_count; ++i) {
        if (system.after[i] == 0u || system.after[i] == system.system_id) return HYR_SYSTEM_INVALID;
    }
    for (uint32_t i = 0u; i < plan->system_count; ++i) {
        if (plan->systems[i].system_id == system.system_id) return HYR_SYSTEM_INVALID;
    }
    if (plan->system_count >= HYR_SYSTEM_MAX_NODES) return HYR_SYSTEM_CAPACITY;
    plan->systems[plan->system_count++] = system;
    return HYR_SYSTEM_OK;
}

static int find_system(const HyrSystemPlan *plan, uint32_t system_id) {
    for (uint32_t i = 0u; i < plan->system_count; ++i) {
        if (plan->systems[i].system_id == system_id) return (int)i;
    }
    return -1;
}

static int resources_conflict(const HyrSystemDesc *left, const HyrSystemDesc *right) {
    return ((left->write_resources & (right->read_resources | right->write_resources)) != 0u) ||
        ((right->write_resources & left->read_resources) != 0u);
}

HyrSystemStatus hyr_system_plan_build(HyrSystemPlan *plan) {
    if (!plan_valid(plan) || plan->built != 0u) return HYR_SYSTEM_INVALID;
    uint8_t edges[HYR_SYSTEM_MAX_NODES][HYR_SYSTEM_MAX_NODES] = {{0}};
    uint8_t selected[HYR_SYSTEM_MAX_NODES] = {0};
    uint8_t batch[HYR_SYSTEM_MAX_NODES] = {0};
    uint8_t indegree[HYR_SYSTEM_MAX_NODES] = {0};

    for (uint32_t i = 0u; i < plan->system_count; ++i) {
        const HyrSystemDesc *system = &plan->systems[i];
        for (uint32_t d = 0u; d < system->dependency_count; ++d) {
            const int dependency = find_system(plan, system->after[d]);
            if (dependency < 0) return HYR_SYSTEM_NOT_FOUND;
            edges[(uint32_t)dependency][i] = 1u;
        }
    }

    for (uint32_t i = 0u; i < plan->system_count; ++i) {
        for (uint32_t j = 0u; j < plan->system_count; ++j) {
            if (i == j) continue;
            const uint8_t phase_i = plan->systems[i].phase;
            const uint8_t phase_j = plan->systems[j].phase;
            if (phase_i < phase_j) edges[i][j] = 1u;
        }
    }

    for (uint32_t i = 0u; i < plan->system_count; ++i) {
        for (uint32_t j = i + 1u; j < plan->system_count; ++j) {
            if (plan->systems[i].phase == plan->systems[j].phase &&
                resources_conflict(&plan->systems[i], &plan->systems[j])) {
                edges[i][j] = 1u;
            }
        }
    }

    for (uint32_t i = 0u; i < plan->system_count; ++i) {
        for (uint32_t j = 0u; j < plan->system_count; ++j) {
            if (edges[i][j] != 0u) {
                if (indegree[j] == UINT8_MAX) return HYR_SYSTEM_CAPACITY;
                ++indegree[j];
            }
        }
    }

    plan->batch_count = 0u;
    for (uint32_t output = 0u; output < plan->system_count; ++output) {
        int candidate = -1;
        for (uint32_t i = 0u; i < plan->system_count; ++i) {
            if (selected[i] != 0u || indegree[i] != 0u) continue;
            if (candidate < 0 ||
                plan->systems[i].phase < plan->systems[(uint32_t)candidate].phase ||
                (plan->systems[i].phase == plan->systems[(uint32_t)candidate].phase &&
                 plan->systems[i].system_id < plan->systems[(uint32_t)candidate].system_id)) {
                candidate = (int)i;
            }
        }
        if (candidate < 0) return HYR_SYSTEM_CYCLE;
        const uint32_t chosen = (uint32_t)candidate;
        selected[chosen] = 1u;
        uint8_t chosen_batch = 0u;
        for (uint32_t prior = 0u; prior < plan->system_count; ++prior) {
            if (edges[prior][chosen] != 0u && batch[prior] >= chosen_batch) {
                if (batch[prior] == UINT8_MAX) return HYR_SYSTEM_CAPACITY;
                chosen_batch = (uint8_t)(batch[prior] + 1u);
            }
        }
        batch[chosen] = chosen_batch;
        if ((uint32_t)chosen_batch + 1u > plan->batch_count) {
            plan->batch_count = (uint32_t)chosen_batch + 1u;
        }
        plan->order[output] = (HyrSystemPlanEntry){(uint8_t)chosen, chosen_batch, 0u};
        for (uint32_t next = 0u; next < plan->system_count; ++next) {
            if (edges[chosen][next] != 0u) {
                if (indegree[next] == 0u) return HYR_SYSTEM_INVALID;
                --indegree[next];
            }
        }
    }
    plan->built = 1u;
    return HYR_SYSTEM_OK;
}

HyrSystemStatus hyr_system_plan_run(
    const HyrSystemPlan *plan, uint64_t tick, HyrSystemRunReport *report) {
    if (!plan_valid(plan) || plan->built != 1u || report == NULL) {
        return HYR_SYSTEM_INVALID;
    }
    HyrSystemRunReport result = {0u, 0u, 0u};
    for (uint32_t batch = 0u; batch < plan->batch_count; ++batch) {
        for (uint32_t i = 0u; i < plan->system_count; ++i) {
            const HyrSystemPlanEntry *entry = &plan->order[i];
            if (entry->batch != batch) continue;
            const HyrSystemDesc *system = &plan->systems[entry->system_index];
            if (system->callback(system->user, tick) != 0) {
                result.failed_system_id = system->system_id;
                *report = result;
                return HYR_SYSTEM_CALLBACK_FAILED;
            }
            ++result.completed;
        }
        ++result.batches_completed;
    }
    *report = result;
    return HYR_SYSTEM_OK;
}

HyrSystemStatus hyr_system_plan_get(
    const HyrSystemPlan *plan, uint32_t order_index,
    HyrSystemDesc *out_system, uint32_t *out_batch) {
    if (!plan_valid(plan) || plan->built != 1u || out_system == NULL ||
        out_batch == NULL || order_index >= plan->system_count) return HYR_SYSTEM_INVALID;
    const HyrSystemPlanEntry entry = plan->order[order_index];
    *out_system = plan->systems[entry.system_index];
    *out_batch = entry.batch;
    return HYR_SYSTEM_OK;
}


/* Host scheduling boundary. Dependencies and resource conflicts are resolved
 * before submission. The executor must join the entire batch before returning.
 * Failure reports count only fully completed batches; partial parallel work is
 * deliberately not guessed by the engine. */
HyrSystemStatus hyr_system_plan_dispatch(
    const HyrSystemPlan *plan, uint64_t tick,
    HyrSystemBatchExecutor executor, void *executor_user,
    HyrSystemRunReport *report)
{
    HyrSystemRunReport result = {0u, 0u, 0u};
    if (!plan_valid(plan) || plan->built != 1u || executor == NULL || report == NULL)
        return HYR_SYSTEM_INVALID;

    for (uint32_t batch = 0u; batch < plan->batch_count; ++batch) {
        HyrSystemTask tasks[HYR_SYSTEM_MAX_NODES];
        size_t task_count = 0u;
        size_t failed_task = SIZE_MAX;
        for (uint32_t i = 0u; i < plan->system_count; ++i) {
            const HyrSystemPlanEntry *entry = &plan->order[i];
            if (entry->batch == batch) {
                const HyrSystemDesc *system = &plan->systems[entry->system_index];
                tasks[task_count++] = (HyrSystemTask){
                    system->system_id, system->callback, system->user, tick
                };
            }
        }
        if (task_count == 0u) continue;
        if (executor(executor_user, tasks, task_count, &failed_task) != 0) {
            if (failed_task < task_count) result.failed_system_id = tasks[failed_task].system_id;
            *report = result;
            return HYR_SYSTEM_CALLBACK_FAILED;
        }
        result.completed += (uint32_t)task_count;
        ++result.batches_completed;
    }
    *report = result;
    return HYR_SYSTEM_OK;
}
