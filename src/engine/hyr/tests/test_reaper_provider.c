#include "hyr/reaper_provider.h"

#include <assert.h>
#include <stdint.h>

int main(void) {
    assert(hyr_reaper_provider_abi_compatible_v1(1U) == 1U);
    assert(hyr_reaper_provider_abi_compatible_v1(2U) == 0U);

    const uint64_t stationary = hyr_reaper_world_motion_hash_v1(0, 0, 60U);
    const uint64_t moving = hyr_reaper_world_motion_hash_v1(65536, 0, 60U);
    assert(stationary != HYR_REAPER_PROVIDER_ERROR_HASH);
    assert(moving != HYR_REAPER_PROVIDER_ERROR_HASH);
    assert(stationary != moving);
    assert(moving == hyr_reaper_world_motion_hash_v1(65536, 0, 60U));

    assert(hyr_reaper_world_motion_hash_v1(0, 0, 60001U) ==
           HYR_REAPER_PROVIDER_ERROR_HASH);
    assert(hyr_reaper_world_motion_hash_v1(INT32_MAX, 0, 1U) ==
           HYR_REAPER_PROVIDER_ERROR_HASH);
    return 0;
}
