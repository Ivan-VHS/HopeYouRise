#ifndef HYR_FRAMEWORK_SUITE_H
#define HYR_FRAMEWORK_SUITE_H

#include "hyr_event_bus.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_CALLBACK_MAX_SUBSCRIPTIONS 64u
#define HYR_DIAGNOSTIC_CAPACITY 128u
#define HYR_CAPABILITY_MAX 64u
#define HYR_EXTENSION_MAX 32u
#define HYR_EXTENSION_ABI_MAJOR 1u
#define HYR_EXTENSION_ABI_MINOR 0u

typedef enum HyrFrameworkStatus {
    HYR_FRAMEWORK_OK = 0,
    HYR_FRAMEWORK_INVALID,
    HYR_FRAMEWORK_CAPACITY,
    HYR_FRAMEWORK_NOT_FOUND,
    HYR_FRAMEWORK_STALE,
    HYR_FRAMEWORK_BUSY,
    HYR_FRAMEWORK_ABI_MISMATCH,
    HYR_FRAMEWORK_CAPABILITY_DENIED,
    HYR_FRAMEWORK_CALLBACK_FAILED,
    HYR_FRAMEWORK_INCOMPLETE,
    HYR_FRAMEWORK_CYCLE
} HyrFrameworkStatus;

/* J-Callback: synchronous, tick-ordered event callback routing. */
typedef int (*HyrEventCallback)(void *user, const HyrEvent *event);

typedef struct HyrCallbackToken {
    uint32_t slot;
    uint32_t generation;
} HyrCallbackToken;

typedef struct HyrCallbackSlot {
    uint32_t event_type;
    uint32_t owner_id;
    uint32_t generation;
    uint64_t registration_sequence;
    HyrEventCallback callback;
    void *user;
    uint8_t active;
    uint8_t reserved[7];
} HyrCallbackSlot;

typedef struct HyrCallbackHub {
    HyrCallbackSlot slots[HYR_CALLBACK_MAX_SUBSCRIPTIONS];
    uint32_t initialized;
    uint32_t dispatching;
    uint64_t next_sequence;
} HyrCallbackHub;

typedef struct HyrCallbackReport {
    uint32_t delivered;
    uint32_t failed_owner_id;
} HyrCallbackReport;

HyrFrameworkStatus hyr_callback_hub_init(HyrCallbackHub *hub);
HyrFrameworkStatus hyr_callback_subscribe(
    HyrCallbackHub *hub, uint32_t owner_id, uint32_t event_type,
    HyrEventCallback callback, void *user, HyrCallbackToken *out_token);
HyrFrameworkStatus hyr_callback_unsubscribe(
    HyrCallbackHub *hub, HyrCallbackToken token);
HyrFrameworkStatus hyr_callback_dispatch(
    HyrCallbackHub *hub, const HyrEvent *event, HyrCallbackReport *report);

/* CodeHH: bounded stable-code diagnostics; the queue never overwrites evidence. */
typedef enum HyrDiagnosticSeverity {
    HYR_DIAGNOSTIC_INFO = 1,
    HYR_DIAGNOSTIC_WARNING = 2,
    HYR_DIAGNOSTIC_ERROR = 3,
    HYR_DIAGNOSTIC_FATAL = 4
} HyrDiagnosticSeverity;

typedef struct HyrDiagnostic {
    uint64_t sequence;
    uint64_t tick;
    uint32_t code_id;
    uint32_t subsystem_id;
    uint32_t object_id;
    uint8_t severity;
    uint8_t reserved[3];
    uint32_t detail_a;
    uint32_t detail_b;
} HyrDiagnostic;

typedef struct HyrDiagnosticQueue {
    HyrDiagnostic entries[HYR_DIAGNOSTIC_CAPACITY];
    uint64_t next_sequence;
    uint32_t head;
    uint32_t count;
    uint32_t initialized;
} HyrDiagnosticQueue;

HyrFrameworkStatus hyr_diagnostic_queue_init(HyrDiagnosticQueue *queue);
HyrFrameworkStatus hyr_diagnostic_push(
    HyrDiagnosticQueue *queue, HyrDiagnostic diagnostic);
HyrFrameworkStatus hyr_diagnostic_peek(
    const HyrDiagnosticQueue *queue, uint32_t index, HyrDiagnostic *out);
HyrFrameworkStatus hyr_diagnostic_pop(
    HyrDiagnosticQueue *queue, HyrDiagnostic *out);
uint32_t hyr_diagnostic_pending(const HyrDiagnosticQueue *queue);

/* Next-gen Actual: capabilities are green only with executable evidence. */
#define HYR_CAPABILITY_DECLARED   UINT8_C(0x01)
#define HYR_CAPABILITY_IMPLEMENTED UINT8_C(0x02)
#define HYR_CAPABILITY_TESTED     UINT8_C(0x04)
#define HYR_CAPABILITY_QUALIFIED  UINT8_C(0x08)
#define HYR_CAPABILITY_COMPLETE  UINT8_C(0x0f)

typedef struct HyrCapabilityDesc {
    uint32_t capability_id; /* 1..64; bit position is capability_id - 1. */
    uint64_t dependency_mask;
    uint8_t evidence_flags;
    uint8_t reserved[3];
} HyrCapabilityDesc;

typedef struct HyrCapabilityRegistry {
    HyrCapabilityDesc entries[HYR_CAPABILITY_MAX];
    uint64_t present_mask;
    uint32_t initialized;
} HyrCapabilityRegistry;

typedef struct HyrCapabilityReport {
    uint32_t failing_capability_id;
    uint8_t missing_evidence;
    uint8_t reserved[3];
    uint64_t visited_mask;
} HyrCapabilityReport;

HyrFrameworkStatus hyr_capability_registry_init(HyrCapabilityRegistry *registry);
HyrFrameworkStatus hyr_capability_register(
    HyrCapabilityRegistry *registry, HyrCapabilityDesc capability);
HyrFrameworkStatus hyr_capability_evaluate(
    const HyrCapabilityRegistry *registry, uint64_t required_mask,
    HyrCapabilityReport *report);

/* New Modern Beast: explicit host-supplied samples and fixed budget accounting. */
typedef struct HyrBeastBudget {
    uint64_t cpu_budget_ns;
    uint64_t gpu_budget_ns; /* zero disables the GPU budget. */
    uint64_t memory_budget_bytes;
} HyrBeastBudget;

typedef struct HyrBeastSample {
    uint64_t cpu_ns;
    uint64_t gpu_ns; /* zero means that no GPU timing sample is available. */
    uint64_t memory_bytes;
} HyrBeastSample;

typedef struct HyrBeastMetrics {
    uint64_t frame_count;
    uint64_t cpu_average_ns;
    uint64_t cpu_peak_ns;
    uint64_t gpu_average_ns;
    uint64_t gpu_peak_ns;
    uint64_t memory_peak_bytes;
    uint64_t cpu_over_budget;
    uint64_t gpu_over_budget;
    uint64_t memory_over_budget;
    uint8_t initialized;
    uint8_t has_gpu_sample;
    uint8_t reserved[6];
} HyrBeastMetrics;

HyrFrameworkStatus hyr_beast_metrics_init(
    HyrBeastMetrics *metrics, HyrBeastBudget budget);
HyrFrameworkStatus hyr_beast_observe(
    HyrBeastMetrics *metrics, HyrBeastBudget budget, HyrBeastSample sample);

/* Passife OPEN: passive, versioned extension registration. Registration does
 * not load code or grant OS access; the host supplies callbacks and grants. */
typedef struct HyrExtensionToken {
    uint32_t slot;
    uint32_t generation;
} HyrExtensionToken;

typedef struct HyrExtensionDesc {
    uint32_t extension_id;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t reserved;
    uint64_t requested_capabilities;
    HyrEventCallback on_event;
    void *user;
} HyrExtensionDesc;

typedef struct HyrExtensionSlot {
    HyrExtensionDesc desc;
    uint32_t generation;
    uint8_t active;
    uint8_t reserved[3];
} HyrExtensionSlot;

typedef struct HyrExtensionRegistry {
    HyrExtensionSlot slots[HYR_EXTENSION_MAX];
    uint32_t initialized;
    uint32_t dispatching;
} HyrExtensionRegistry;

typedef struct HyrExtensionReport {
    uint32_t called;
    uint32_t failed_extension_id;
} HyrExtensionReport;

HyrFrameworkStatus hyr_extension_registry_init(HyrExtensionRegistry *registry);
HyrFrameworkStatus hyr_extension_register(
    HyrExtensionRegistry *registry, HyrExtensionDesc extension,
    uint64_t host_granted_capabilities, HyrExtensionToken *out_token);
HyrFrameworkStatus hyr_extension_unregister(
    HyrExtensionRegistry *registry, HyrExtensionToken token);
HyrFrameworkStatus hyr_extension_dispatch(
    HyrExtensionRegistry *registry, const HyrEvent *event,
    HyrExtensionReport *report);

#ifdef __cplusplus
}
#endif
#endif
