#ifndef HYR_REAPER_PROVIDER_H
#define HYR_REAPER_PROVIDER_H

#include <stdint.h>

#if defined(_WIN32)
#  if defined(HYR_REAPER_PROVIDER_BUILD)
#    define HYR_REAPER_PROVIDER_API __declspec(dllexport)
#  else
#    define HYR_REAPER_PROVIDER_API __declspec(dllimport)
#  endif
#else
#  define HYR_REAPER_PROVIDER_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_REAPER_PROVIDER_ABI_VERSION UINT32_C(1)
#define HYR_REAPER_PROVIDER_ERROR_HASH UINT64_MAX

HYR_REAPER_PROVIDER_API uint32_t hyr_reaper_provider_abi_compatible_v1(uint32_t requested_abi);
/* Runs the real fixed-step C17 world and returns its canonical state hash. */
HYR_REAPER_PROVIDER_API uint64_t hyr_reaper_world_motion_hash_v1(
    int32_t velocity_x_q16,
    int32_t velocity_y_q16,
    uint32_t steps
);

#ifdef __cplusplus
}
#endif

#endif
