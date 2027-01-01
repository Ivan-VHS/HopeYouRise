#include "hyr/reaper_provider.h"
#include "hyr/hyr.h"

#include <stdint.h>

uint32_t hyr_reaper_provider_abi_compatible_v1(uint32_t requested_abi) {
    return requested_abi == HYR_REAPER_PROVIDER_ABI_VERSION ? UINT32_C(1) : UINT32_C(0);
}

uint64_t hyr_reaper_world_motion_hash_v1(
    int32_t velocity_x_q16,
    int32_t velocity_y_q16,
    uint32_t steps
) {
    enum { HYR_REAPER_MAX_STEPS = 60000 };
    const uint64_t elapsed_per_tick_ns = UINT64_C(16666667);
    HyrWorld world;
    HyrHandle entity;
    HyrReport report;

    if (steps > HYR_REAPER_MAX_STEPS ||
        velocity_x_q16 < -(INT32_C(1) << 28) ||
        velocity_x_q16 > (INT32_C(1) << 28) ||
        velocity_y_q16 < -(INT32_C(1) << 28) ||
        velocity_y_q16 > (INT32_C(1) << 28)) {
        return HYR_REAPER_PROVIDER_ERROR_HASH;
    }

    if (hyr_world_init(&world, UINT64_C(0x5250524859520001), 60U) != HYR_OK) {
        return HYR_REAPER_PROVIDER_ERROR_HASH;
    }
    if (hyr_entity_create(&world, &entity) != HYR_OK) {
        return HYR_REAPER_PROVIDER_ERROR_HASH;
    }
    if (hyr_transform_set(&world, entity, (HyrTransform){
            0, 0, HYR_Q16_ONE, HYR_Q16_ONE
        }) != HYR_OK) {
        return HYR_REAPER_PROVIDER_ERROR_HASH;
    }
    if (hyr_velocity_set(&world, entity, velocity_x_q16, velocity_y_q16) != HYR_OK) {
        return HYR_REAPER_PROVIDER_ERROR_HASH;
    }

    for (uint32_t index = 0U; index < steps; ++index) {
        if (hyr_advance(&world, elapsed_per_tick_ns, 1U, &report) != HYR_OK ||
            report.steps != 1U) {
            return HYR_REAPER_PROVIDER_ERROR_HASH;
        }
    }

    {
        uint64_t hash = 0U;
        if (hyr_world_state_hash(&world, &hash) != HYR_OK) {
            return HYR_REAPER_PROVIDER_ERROR_HASH;
        }
        return hash;
    }
}
