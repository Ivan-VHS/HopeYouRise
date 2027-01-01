#include "hyr/hyr_framework_suite.h"

#include <string.h>

static int event_valid(const HyrEvent *event) {
    return event != NULL && event->type_id != 0u &&
        event->payload_size <= HYR_EVENT_PAYLOAD_BYTES &&
        ((event->source_id == 0u) == (event->source_generation == 0u));
}

HyrFrameworkStatus hyr_callback_hub_init(HyrCallbackHub *hub) {
    if (hub == NULL) return HYR_FRAMEWORK_INVALID;
    memset(hub, 0, sizeof(*hub));
    for (uint32_t i = 0u; i < HYR_CALLBACK_MAX_SUBSCRIPTIONS; ++i) {
        hub->slots[i].generation = 1u;
    }
    hub->next_sequence = 1u;
    hub->initialized = 1u;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_callback_subscribe(
    HyrCallbackHub *hub, uint32_t owner_id, uint32_t event_type,
    HyrEventCallback callback, void *user, HyrCallbackToken *out_token) {
    if (hub == NULL || hub->initialized != 1u || owner_id == 0u ||
        event_type == 0u || callback == NULL || out_token == NULL) {
        return HYR_FRAMEWORK_INVALID;
    }
    if (hub->dispatching != 0u) return HYR_FRAMEWORK_BUSY;
    if (hub->next_sequence == UINT64_MAX) return HYR_FRAMEWORK_CAPACITY;
    for (uint32_t i = 0u; i < HYR_CALLBACK_MAX_SUBSCRIPTIONS; ++i) {
        HyrCallbackSlot *slot = &hub->slots[i];
        if (slot->active == 0u) {
            const uint32_t generation = slot->generation;
            memset(slot, 0, sizeof(*slot));
            slot->generation = generation;
            slot->registration_sequence = hub->next_sequence++;
            slot->event_type = event_type;
            slot->owner_id = owner_id;
            slot->callback = callback;
            slot->user = user;
            slot->active = 1u;
            out_token->slot = i;
            out_token->generation = generation;
            return HYR_FRAMEWORK_OK;
        }
    }
    return HYR_FRAMEWORK_CAPACITY;
}

HyrFrameworkStatus hyr_callback_unsubscribe(
    HyrCallbackHub *hub, HyrCallbackToken token) {
    if (hub == NULL || hub->initialized != 1u ||
        token.slot >= HYR_CALLBACK_MAX_SUBSCRIPTIONS || token.generation == 0u) {
        return HYR_FRAMEWORK_INVALID;
    }
    if (hub->dispatching != 0u) return HYR_FRAMEWORK_BUSY;
    HyrCallbackSlot *slot = &hub->slots[token.slot];
    if (slot->active != 1u || slot->generation != token.generation) {
        return HYR_FRAMEWORK_STALE;
    }
    if (slot->generation == UINT32_MAX) {
        slot->active = 2u;
        slot->callback = NULL;
        slot->user = NULL;
    } else {
        const uint32_t next_generation = slot->generation + 1u;
        memset(slot, 0, sizeof(*slot));
        slot->generation = next_generation;
    }
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_callback_dispatch(
    HyrCallbackHub *hub, const HyrEvent *event, HyrCallbackReport *report) {
    if (hub == NULL || hub->initialized != 1u || !event_valid(event) ||
        report == NULL) return HYR_FRAMEWORK_INVALID;
    if (hub->dispatching != 0u) return HYR_FRAMEWORK_BUSY;
    report->delivered = 0u;
    report->failed_owner_id = 0u;
    hub->dispatching = 1u;
    uint64_t last_sequence = 0u;
    for (uint32_t delivered = 0u; delivered < HYR_CALLBACK_MAX_SUBSCRIPTIONS; ++delivered) {
        const HyrCallbackSlot *next = NULL;
        for (uint32_t i = 0u; i < HYR_CALLBACK_MAX_SUBSCRIPTIONS; ++i) {
            const HyrCallbackSlot *candidate = &hub->slots[i];
            if (candidate->active != 1u || candidate->event_type != event->type_id ||
                candidate->registration_sequence <= last_sequence) continue;
            if (next == NULL ||
                candidate->registration_sequence < next->registration_sequence) {
                next = candidate;
            }
        }
        if (next == NULL) break;
        if (next->callback == NULL || next->callback(next->user, event) != 0) {
            report->failed_owner_id = next->owner_id;
            hub->dispatching = 0u;
            return HYR_FRAMEWORK_CALLBACK_FAILED;
        }
        ++report->delivered;
        last_sequence = next->registration_sequence;
    }
    hub->dispatching = 0u;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_diagnostic_queue_init(HyrDiagnosticQueue *queue) {
    if (queue == NULL) return HYR_FRAMEWORK_INVALID;
    memset(queue, 0, sizeof(*queue));
    queue->next_sequence = 1u;
    queue->initialized = 1u;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_diagnostic_push(
    HyrDiagnosticQueue *queue, HyrDiagnostic diagnostic) {
    if (queue == NULL || queue->initialized != 1u ||
        diagnostic.code_id == 0u || diagnostic.subsystem_id == 0u ||
        diagnostic.severity < HYR_DIAGNOSTIC_INFO ||
        diagnostic.severity > HYR_DIAGNOSTIC_FATAL ||
        diagnostic.reserved[0] != 0u || diagnostic.reserved[1] != 0u ||
        diagnostic.reserved[2] != 0u) return HYR_FRAMEWORK_INVALID;
    if (queue->count >= HYR_DIAGNOSTIC_CAPACITY ||
        queue->next_sequence == UINT64_MAX) return HYR_FRAMEWORK_CAPACITY;
    const uint32_t tail = (queue->head + queue->count) % HYR_DIAGNOSTIC_CAPACITY;
    diagnostic.sequence = queue->next_sequence++;
    queue->entries[tail] = diagnostic;
    ++queue->count;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_diagnostic_peek(
    const HyrDiagnosticQueue *queue, uint32_t index, HyrDiagnostic *out) {
    if (queue == NULL || queue->initialized != 1u || out == NULL) {
        return HYR_FRAMEWORK_INVALID;
    }
    if (index >= queue->count) return HYR_FRAMEWORK_NOT_FOUND;
    const uint32_t slot = (queue->head + index) % HYR_DIAGNOSTIC_CAPACITY;
    *out = queue->entries[slot];
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_diagnostic_pop(
    HyrDiagnosticQueue *queue, HyrDiagnostic *out) {
    if (queue == NULL || queue->initialized != 1u || out == NULL) {
        return HYR_FRAMEWORK_INVALID;
    }
    if (queue->count == 0u) return HYR_FRAMEWORK_NOT_FOUND;
    *out = queue->entries[queue->head];
    memset(&queue->entries[queue->head], 0, sizeof(queue->entries[queue->head]));
    queue->head = (queue->head + 1u) % HYR_DIAGNOSTIC_CAPACITY;
    --queue->count;
    return HYR_FRAMEWORK_OK;
}

uint32_t hyr_diagnostic_pending(const HyrDiagnosticQueue *queue) {
    return queue != NULL && queue->initialized == 1u ? queue->count : 0u;
}

HyrFrameworkStatus hyr_capability_registry_init(HyrCapabilityRegistry *registry) {
    if (registry == NULL) return HYR_FRAMEWORK_INVALID;
    memset(registry, 0, sizeof(*registry));
    registry->initialized = 1u;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_capability_register(
    HyrCapabilityRegistry *registry, HyrCapabilityDesc capability) {
    if (registry == NULL || registry->initialized != 1u ||
        capability.capability_id == 0u ||
        capability.capability_id > HYR_CAPABILITY_MAX ||
        (capability.evidence_flags & (uint8_t)~HYR_CAPABILITY_COMPLETE) != 0u ||
        capability.reserved[0] != 0u || capability.reserved[1] != 0u ||
        capability.reserved[2] != 0u) return HYR_FRAMEWORK_INVALID;
    const uint32_t index = capability.capability_id - 1u;
    const uint64_t bit = UINT64_C(1) << index;
    if ((registry->present_mask & bit) != 0u) return HYR_FRAMEWORK_INVALID;
    if ((capability.dependency_mask & bit) != 0u) return HYR_FRAMEWORK_CYCLE;
    registry->entries[index] = capability;
    registry->present_mask |= bit;
    return HYR_FRAMEWORK_OK;
}

static HyrFrameworkStatus capability_visit(
    const HyrCapabilityRegistry *registry, uint32_t index,
    uint64_t *visiting, uint64_t *done, HyrCapabilityReport *report) {
    const uint64_t bit = UINT64_C(1) << index;
    if ((*done & bit) != 0u) return HYR_FRAMEWORK_OK;
    if ((*visiting & bit) != 0u) {
        report->failing_capability_id = index + 1u;
        return HYR_FRAMEWORK_CYCLE;
    }
    if ((registry->present_mask & bit) == 0u) {
        report->failing_capability_id = index + 1u;
        report->missing_evidence = HYR_CAPABILITY_COMPLETE;
        return HYR_FRAMEWORK_INCOMPLETE;
    }
    const HyrCapabilityDesc *entry = &registry->entries[index];
    const uint8_t missing = (uint8_t)(HYR_CAPABILITY_COMPLETE & (uint8_t)~entry->evidence_flags);
    report->visited_mask |= bit;
    if (missing != 0u) {
        report->failing_capability_id = index + 1u;
        report->missing_evidence = missing;
        return HYR_FRAMEWORK_INCOMPLETE;
    }
    *visiting |= bit;
    for (uint32_t dependency = 0u; dependency < HYR_CAPABILITY_MAX; ++dependency) {
        const uint64_t dependency_bit = UINT64_C(1) << dependency;
        if ((entry->dependency_mask & dependency_bit) == 0u) continue;
        HyrFrameworkStatus status = capability_visit(
            registry, dependency, visiting, done, report);
        if (status != HYR_FRAMEWORK_OK) return status;
    }
    *visiting &= ~bit;
    *done |= bit;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_capability_evaluate(
    const HyrCapabilityRegistry *registry, uint64_t required_mask,
    HyrCapabilityReport *report) {
    if (registry == NULL || registry->initialized != 1u || report == NULL ||
        required_mask == 0u) return HYR_FRAMEWORK_INVALID;
    memset(report, 0, sizeof(*report));
    uint64_t visiting = 0u;
    uint64_t done = 0u;
    for (uint32_t index = 0u; index < HYR_CAPABILITY_MAX; ++index) {
        if ((required_mask & (UINT64_C(1) << index)) == 0u) continue;
        HyrFrameworkStatus status = capability_visit(
            registry, index, &visiting, &done, report);
        if (status != HYR_FRAMEWORK_OK) return status;
    }
    return HYR_FRAMEWORK_OK;
}

static uint64_t average_step(uint64_t average, uint64_t sample) {
    if (sample >= average) return average + (sample - average) / 16u;
    return average - (average - sample) / 16u;
}

HyrFrameworkStatus hyr_beast_metrics_init(
    HyrBeastMetrics *metrics, HyrBeastBudget budget) {
    if (metrics == NULL || budget.cpu_budget_ns == 0u ||
        budget.memory_budget_bytes == 0u) return HYR_FRAMEWORK_INVALID;
    memset(metrics, 0, sizeof(*metrics));
    metrics->initialized = 1u;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_beast_observe(
    HyrBeastMetrics *metrics, HyrBeastBudget budget, HyrBeastSample sample) {
    if (metrics == NULL || metrics->initialized != 1u ||
        budget.cpu_budget_ns == 0u || budget.memory_budget_bytes == 0u) {
        return HYR_FRAMEWORK_INVALID;
    }
    if (metrics->frame_count == UINT64_MAX) return HYR_FRAMEWORK_CAPACITY;
    if (metrics->frame_count == 0u) metrics->cpu_average_ns = sample.cpu_ns;
    else metrics->cpu_average_ns = average_step(metrics->cpu_average_ns, sample.cpu_ns);
    if (sample.gpu_ns != 0u) {
        if (metrics->has_gpu_sample == 0u) metrics->gpu_average_ns = sample.gpu_ns;
        else metrics->gpu_average_ns = average_step(metrics->gpu_average_ns, sample.gpu_ns);
        metrics->has_gpu_sample = 1u;
    }
    if (sample.cpu_ns > metrics->cpu_peak_ns) metrics->cpu_peak_ns = sample.cpu_ns;
    if (sample.gpu_ns > metrics->gpu_peak_ns) metrics->gpu_peak_ns = sample.gpu_ns;
    if (sample.memory_bytes > metrics->memory_peak_bytes) {
        metrics->memory_peak_bytes = sample.memory_bytes;
    }
    if (sample.cpu_ns > budget.cpu_budget_ns) ++metrics->cpu_over_budget;
    if (budget.gpu_budget_ns != 0u && sample.gpu_ns != 0u &&
        sample.gpu_ns > budget.gpu_budget_ns) ++metrics->gpu_over_budget;
    if (sample.memory_bytes > budget.memory_budget_bytes) ++metrics->memory_over_budget;
    ++metrics->frame_count;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_extension_registry_init(HyrExtensionRegistry *registry) {
    if (registry == NULL) return HYR_FRAMEWORK_INVALID;
    memset(registry, 0, sizeof(*registry));
    for (uint32_t i = 0u; i < HYR_EXTENSION_MAX; ++i) {
        registry->slots[i].generation = 1u;
    }
    registry->initialized = 1u;
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_extension_register(
    HyrExtensionRegistry *registry, HyrExtensionDesc extension,
    uint64_t host_granted_capabilities, HyrExtensionToken *out_token) {
    if (registry == NULL || registry->initialized != 1u ||
        extension.extension_id == 0u || extension.on_event == NULL ||
        extension.reserved != 0u || out_token == NULL) return HYR_FRAMEWORK_INVALID;
    if (registry->dispatching != 0u) return HYR_FRAMEWORK_BUSY;
    if (extension.abi_major != HYR_EXTENSION_ABI_MAJOR ||
        extension.abi_minor > HYR_EXTENSION_ABI_MINOR) return HYR_FRAMEWORK_ABI_MISMATCH;
    if ((extension.requested_capabilities & ~host_granted_capabilities) != 0u) {
        return HYR_FRAMEWORK_CAPABILITY_DENIED;
    }
    for (uint32_t i = 0u; i < HYR_EXTENSION_MAX; ++i) {
        HyrExtensionSlot *slot = &registry->slots[i];
        if (slot->active == 1u && slot->desc.extension_id == extension.extension_id) {
            return HYR_FRAMEWORK_INVALID;
        }
    }
    for (uint32_t i = 0u; i < HYR_EXTENSION_MAX; ++i) {
        HyrExtensionSlot *slot = &registry->slots[i];
        if (slot->active == 0u) {
            const uint32_t generation = slot->generation;
            memset(slot, 0, sizeof(*slot));
            slot->generation = generation;
            slot->desc = extension;
            slot->active = 1u;
            out_token->slot = i;
            out_token->generation = generation;
            return HYR_FRAMEWORK_OK;
        }
    }
    return HYR_FRAMEWORK_CAPACITY;
}

HyrFrameworkStatus hyr_extension_unregister(
    HyrExtensionRegistry *registry, HyrExtensionToken token) {
    if (registry == NULL || registry->initialized != 1u ||
        token.slot >= HYR_EXTENSION_MAX || token.generation == 0u) {
        return HYR_FRAMEWORK_INVALID;
    }
    if (registry->dispatching != 0u) return HYR_FRAMEWORK_BUSY;
    HyrExtensionSlot *slot = &registry->slots[token.slot];
    if (slot->active != 1u || slot->generation != token.generation) {
        return HYR_FRAMEWORK_STALE;
    }
    if (slot->generation == UINT32_MAX) {
        slot->active = 2u;
        memset(&slot->desc, 0, sizeof(slot->desc));
    } else {
        const uint32_t next_generation = slot->generation + 1u;
        memset(slot, 0, sizeof(*slot));
        slot->generation = next_generation;
    }
    return HYR_FRAMEWORK_OK;
}

HyrFrameworkStatus hyr_extension_dispatch(
    HyrExtensionRegistry *registry, const HyrEvent *event,
    HyrExtensionReport *report) {
    if (registry == NULL || registry->initialized != 1u ||
        !event_valid(event) || report == NULL) return HYR_FRAMEWORK_INVALID;
    if (registry->dispatching != 0u) return HYR_FRAMEWORK_BUSY;
    report->called = 0u;
    report->failed_extension_id = 0u;
    registry->dispatching = 1u;
    for (uint32_t i = 0u; i < HYR_EXTENSION_MAX; ++i) {
        const HyrExtensionSlot *slot = &registry->slots[i];
        if (slot->active != 1u) continue;
        if (slot->desc.on_event(slot->desc.user, event) != 0) {
            report->failed_extension_id = slot->desc.extension_id;
            registry->dispatching = 0u;
            return HYR_FRAMEWORK_CALLBACK_FAILED;
        }
        ++report->called;
    }
    registry->dispatching = 0u;
    return HYR_FRAMEWORK_OK;
}
