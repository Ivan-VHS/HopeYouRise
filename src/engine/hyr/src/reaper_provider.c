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


#include "reaper/provider_sdk_v1.h"

static ReaperTypedStatus hyr_motion_hash_handler(
    void *context, const ReaperTypedValue *arguments, size_t count, ReaperTypedValue *result
) {
    (void)context;
    if (arguments == NULL || result == NULL || count != 3U ||
        arguments[0].kind != REAPER_TYPED_I64 ||
        arguments[1].kind != REAPER_TYPED_I64 ||
        arguments[2].kind != REAPER_TYPED_U64 ||
        arguments[0].as.i64 < INT32_MIN || arguments[0].as.i64 > INT32_MAX ||
        arguments[1].as.i64 < INT32_MIN || arguments[1].as.i64 > INT32_MAX ||
        arguments[2].as.u64 > UINT32_MAX)
        return REAPER_TYPED_INVALID_ARGUMENT;
    const uint64_t hash = hyr_reaper_world_motion_hash_v1(
        (int32_t)arguments[0].as.i64, (int32_t)arguments[1].as.i64,
        (uint32_t)arguments[2].as.u64);
    if (hash == HYR_REAPER_PROVIDER_ERROR_HASH) return REAPER_TYPED_HANDLER_ERROR;
    result->kind = REAPER_TYPED_U64;
    result->flags = 0U;
    result->as.u64 = hash;
    return REAPER_TYPED_OK;
}

int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host) {
    static const ReaperTypedArgumentSpec args[] = {
        {.kind = REAPER_TYPED_I64}, {.kind = REAPER_TYPED_I64}, {.kind = REAPER_TYPED_U64}
    };
    static const ReaperTypedOperationSpec operation = {
        .domain = "world", .name = "motion_hash",
        .abi_major = 1U, .abi_minor = 0U, .required_capabilities = 0U,
        .arguments = args, .argument_count = 3U,
        .result = {.kind = REAPER_TYPED_U64},
        .handler = hyr_motion_hash_handler, .context = NULL
    };
    static const ReaperProviderExportV1 provider_export = {
        .struct_size = (uint32_t)sizeof(ReaperProviderExportV1),
        .contract_suffix = "world.motion_hash",
        .domain = "world", .name = "motion_hash",
        .abi_major = 1U, .abi_minor = 0U, .effects = 0U,
        .operation = &operation
    };
    if (host == NULL || host->struct_size < (uint32_t)sizeof(*host) ||
        host->abi_version != REAPER_PROVIDER_SDK_ABI_VERSION ||
        host->identity == NULL || host->register_export == NULL)
        return REAPER_PROVIDER_SDK_ABI_MISMATCH;
    return host->register_export(host->context, &provider_export);
}
