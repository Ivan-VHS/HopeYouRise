#ifndef HYR_REAPER_PROVIDER_H
#define HYR_REAPER_PROVIDER_H

#include "hyr/hyr_rollback.h"
#include "reaper/ecosystem_provider.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_REAPER_PROVIDER_SCHEMA_VERSION UINT32_C(1)
#define HYR_REAPER_PROVIDER_MAX_STEP_STEPS UINT32_C(64)
#define HYR_REAPER_PROVIDER_MAX_ELAPSED_NS UINT64_C(1000000000)

typedef enum HyrReaperProviderOperationV1 {
    HYR_REAPER_OP_WORLD_INIT = 1,
    HYR_REAPER_OP_SIMULATION_STEP = 2,
    HYR_REAPER_OP_WORLD_STATE_HASH = 3,
    HYR_REAPER_OP_COLLISION_QUERY = 4,
    HYR_REAPER_OP_RENDER_COMMANDS = 5,
    HYR_REAPER_OP_ROLLBACK_CAPTURE = 6,
    HYR_REAPER_OP_ROLLBACK_RESTORE = 7
} HyrReaperProviderOperationV1;

typedef struct HyrReaperProviderCommandHeaderV1 {
    uint32_t schema_version;
    uint32_t operation;
} HyrReaperProviderCommandHeaderV1;

typedef struct HyrReaperProviderWorldInitV1 {
    HyrReaperProviderCommandHeaderV1 header;
    uint64_t world_id;
    uint32_t tick_hz;
    uint32_t reserved;
} HyrReaperProviderWorldInitV1;

typedef struct HyrReaperProviderSimulationStepV1 {
    HyrReaperProviderCommandHeaderV1 header;
    uint64_t elapsed_ns;
    uint32_t max_steps;
    uint32_t reserved;
} HyrReaperProviderSimulationStepV1;

typedef struct HyrReaperProviderRenderCommandsV1 {
    HyrReaperProviderCommandHeaderV1 header;
    HyrCamera camera;
    uint32_t reserved;
} HyrReaperProviderRenderCommandsV1;

typedef struct HyrReaperProviderRollbackRestoreV1 {
    HyrReaperProviderCommandHeaderV1 header;
    uint64_t tick;
} HyrReaperProviderRollbackRestoreV1;

/* The world and rollback storage are host-owned; the adapter owns neither. */
typedef struct HyrReaperProviderContextV1 {
    HyrWorld *world;
    HyrRollbackEntry *rollback_entries;
    size_t rollback_capacity;
    HyrRollbackBuffer rollback;
    uint32_t rollback_ready;
} HyrReaperProviderContextV1;

typedef struct HyrReaperProviderResultV1 {
    uint32_t schema_version;
    uint32_t operation;
    int32_t domain_status;
    uint32_t item_count;
    uint32_t required_count;
    uint32_t payload_bytes;
} HyrReaperProviderResultV1;

/* Exported module initializer resolved by Reaper's provider module host. */
ReaperEcosystemStatus rpr_hope_you_rise_provider_v1(
    void *host_context,
    ReaperEcosystemProviderDescriptorV1 *out_descriptor
);

#ifdef __cplusplus
}
#endif

#endif /* HYR_REAPER_PROVIDER_H */
