#include "hyr/hyr_reaper_provider.h"

#include <string.h>

static int32_t write_result(
    ReaperEcosystemResponseV1 *response,
    uint32_t operation,
    HyrStatus domain_status,
    uint32_t item_count,
    uint32_t required_count,
    const void *payload,
    size_t payload_bytes
) {
    HyrReaperProviderResultV1 result;
    size_t total_bytes;

    if (response == NULL || response->output == NULL ||
        response->output_capacity < sizeof(result) ||
        payload_bytes > UINT32_MAX ||
        (payload_bytes > 0U && payload == NULL) ||
        payload_bytes > response->output_capacity - sizeof(result)) {
        return -1;
    }

    result.schema_version = HYR_REAPER_PROVIDER_SCHEMA_VERSION;
    result.operation = operation;
    result.domain_status = (int32_t)domain_status;
    result.item_count = item_count;
    result.required_count = required_count;
    result.payload_bytes = (uint32_t)payload_bytes;
    total_bytes = sizeof(result) + payload_bytes;

    (void)memcpy(response->output, &result, sizeof(result));
    if (payload_bytes > 0U) {
        unsigned char *output = (unsigned char *)response->output;
        (void)memcpy(output + sizeof(result), payload, payload_bytes);
    }
    response->output_bytes = total_bytes;
    return 0;
}

static int32_t write_buffer_small(
    ReaperEcosystemResponseV1 *response,
    uint32_t operation,
    uint32_t required_count
) {
    return write_result(
        response, operation, HYR_BUFFER_SMALL, 0U, required_count, NULL, 0U
    );
}

static int32_t hyr_reaper_invoke(
    void *provider_context,
    const ReaperEcosystemRequestV1 *request,
    ReaperEcosystemResponseV1 *response
) {
    HyrReaperProviderContextV1 *context =
        (HyrReaperProviderContextV1 *)provider_context;
    HyrReaperProviderCommandHeaderV1 header;

    if (context == NULL || context->world == NULL ||
        request == NULL || response == NULL ||
        request->abi_version != REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION ||
        request->struct_size < (uint32_t)sizeof(*request) ||
        response->abi_version != REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION ||
        response->struct_size < (uint32_t)sizeof(*response) ||
        request->capability != REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE ||
        request->required_effects != 0U ||
        request->input == NULL ||
        request->input_bytes < sizeof(header) ||
        request->input_bytes > 64U) {
        return -1;
    }

    (void)memcpy(&header, request->input, sizeof(header));
    if (header.schema_version != HYR_REAPER_PROVIDER_SCHEMA_VERSION) {
        return -1;
    }

    switch ((HyrReaperProviderOperationV1)header.operation) {
        case HYR_REAPER_OP_WORLD_INIT: {
            HyrReaperProviderWorldInitV1 command;
            HyrStatus status;

            if (request->input_bytes != sizeof(command)) return -1;
            (void)memcpy(&command, request->input, sizeof(command));
            if (command.reserved != 0U) return -1;
            status = hyr_world_init(
                context->world, command.world_id, command.tick_hz
            );
            context->rollback_ready = 0U;
            if (status == HYR_OK && context->rollback_entries != NULL &&
                context->rollback_capacity > 0U) {
                if (context->rollback_capacity > 256U ||
                    hyr_rollback_init(
                        &context->rollback,
                        context->rollback_entries,
                        context->rollback_capacity,
                        command.world_id
                    ) != HYR_OK) {
                    context->rollback_ready = 0U;
                    return write_result(
                        response, header.operation, HYR_INVALID, 0U, 0U, NULL, 0U
                    );
                }
                context->rollback_ready = 1U;
            }
            return write_result(
                response, header.operation, status, 0U, 0U, NULL, 0U
            );
        }

        case HYR_REAPER_OP_SIMULATION_STEP: {
            HyrReaperProviderSimulationStepV1 command;
            HyrReport report;
            HyrStatus status;

            if (request->input_bytes != sizeof(command)) return -1;
            (void)memcpy(&command, request->input, sizeof(command));
            if (command.reserved != 0U ||
                command.max_steps == 0U ||
                command.max_steps > HYR_REAPER_PROVIDER_MAX_STEP_STEPS ||
                command.elapsed_ns > HYR_REAPER_PROVIDER_MAX_ELAPSED_NS) {
                return write_result(
                    response, header.operation, HYR_INVALID, 0U, 0U, NULL, 0U
                );
            }
            memset(&report, 0, sizeof(report));
            status = hyr_advance(
                context->world, command.elapsed_ns, command.max_steps, &report
            );
            return write_result(
                response, header.operation, status, 1U, 1U,
                &report, sizeof(report)
            );
        }

        case HYR_REAPER_OP_WORLD_STATE_HASH: {
            uint64_t state_hash = 0U;
            HyrStatus status;

            if (request->input_bytes != sizeof(header)) return -1;
            status = hyr_world_state_hash(context->world, &state_hash);
            return write_result(
                response, header.operation, status, 1U, 1U,
                &state_hash, sizeof(state_hash)
            );
        }

        case HYR_REAPER_OP_COLLISION_QUERY: {
            HyrPair pairs[HYR_MAX_PAIRS];
            size_t required = 0U;
            HyrStatus status;
            size_t payload_bytes;

            if (request->input_bytes != sizeof(header)) return -1;
            status = hyr_collide_aabb(
                context->world, pairs, HYR_MAX_PAIRS, &required
            );
            if (required > UINT32_MAX) return -1;
            if (status != HYR_OK) {
                return write_result(
                    response, header.operation, status, 0U,
                    (uint32_t)required, NULL, 0U
                );
            }
            payload_bytes = required * sizeof(pairs[0]);
            if (response->output_capacity < sizeof(HyrReaperProviderResultV1) ||
                payload_bytes >
                    response->output_capacity - sizeof(HyrReaperProviderResultV1)) {
                return write_buffer_small(
                    response, header.operation, (uint32_t)required
                );
            }
            return write_result(
                response, header.operation, status,
                (uint32_t)required, (uint32_t)required,
                pairs, payload_bytes
            );
        }

        case HYR_REAPER_OP_RENDER_COMMANDS: {
            HyrReaperProviderRenderCommandsV1 command;
            HyrDrawCommand commands[HYR_MAX_ENTITIES];
            size_t required = 0U;
            size_t payload_bytes;
            HyrStatus status;

            if (request->input_bytes != sizeof(command)) return -1;
            (void)memcpy(&command, request->input, sizeof(command));
            if (command.reserved != 0U) return -1;
            status = hyr_build_draw_list(
                context->world, command.camera,
                commands, HYR_MAX_ENTITIES, &required
            );
            if (required > UINT32_MAX) return -1;
            if (status != HYR_OK) {
                return write_result(
                    response, header.operation, status, 0U,
                    (uint32_t)required, NULL, 0U
                );
            }
            payload_bytes = required * sizeof(commands[0]);
            if (response->output_capacity < sizeof(HyrReaperProviderResultV1) ||
                payload_bytes >
                    response->output_capacity - sizeof(HyrReaperProviderResultV1)) {
                return write_buffer_small(
                    response, header.operation, (uint32_t)required
                );
            }
            return write_result(
                response, header.operation, status,
                (uint32_t)required, (uint32_t)required,
                commands, payload_bytes
            );
        }

        case HYR_REAPER_OP_ROLLBACK_CAPTURE: {
            HyrStatus status;
            if (request->input_bytes != sizeof(header)) return -1;
            if (context->rollback_ready == 0U) {
                status = HYR_INVALID;
            } else {
                status = hyr_rollback_capture(&context->rollback, context->world);
            }
            return write_result(
                response, header.operation, status, 0U, 0U, NULL, 0U
            );
        }

        case HYR_REAPER_OP_ROLLBACK_RESTORE: {
            HyrReaperProviderRollbackRestoreV1 command;
            HyrStatus status;
            uint64_t state_hash = 0U;
            size_t payload_bytes = 0U;

            if (request->input_bytes != sizeof(command)) return -1;
            (void)memcpy(&command, request->input, sizeof(command));
            if (context->rollback_ready == 0U) {
                status = HYR_INVALID;
            } else {
                status = hyr_rollback_restore(
                    &context->rollback, context->world, command.tick
                );
                if (status == HYR_OK) {
                    status = hyr_world_state_hash(context->world, &state_hash);
                    if (status == HYR_OK) payload_bytes = sizeof(state_hash);
                }
            }
            return write_result(
                response, header.operation, status,
                payload_bytes > 0U ? 1U : 0U,
                payload_bytes > 0U ? 1U : 0U,
                payload_bytes > 0U ? &state_hash : NULL,
                payload_bytes
            );
        }

        default:
            return -1;
    }
}

#if defined(_WIN32)
#define HYR_REAPER_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define HYR_REAPER_EXPORT __attribute__((visibility("default")))
#else
#define HYR_REAPER_EXPORT
#endif

HYR_REAPER_EXPORT ReaperEcosystemStatus rpr_hope_you_rise_provider_v1(
    void *host_context,
    ReaperEcosystemProviderDescriptorV1 *out_descriptor
) {
    HyrReaperProviderContextV1 *context =
        (HyrReaperProviderContextV1 *)host_context;

    if (context == NULL || context->world == NULL ||
        out_descriptor == NULL) {
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }
    if (context->rollback_capacity > 0U &&
        (context->rollback_entries == NULL ||
         context->rollback_capacity > 256U)) {
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }

    context->rollback_ready = 0U;
    memset(&context->rollback, 0, sizeof(context->rollback));
    memset(out_descriptor, 0, sizeof(*out_descriptor));
    out_descriptor->abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    out_descriptor->struct_size = (uint32_t)sizeof(*out_descriptor);
    out_descriptor->repository_id = "hope-you-rise";
    out_descriptor->capabilities = REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE;
    out_descriptor->allowed_effects = 0U;
    out_descriptor->max_request_bytes = 64U;
    out_descriptor->max_response_bytes = REAPER_ECOSYSTEM_MAX_MESSAGE_BYTES;
    out_descriptor->invoke = hyr_reaper_invoke;
    out_descriptor->provider_context = context;
    return REAPER_ECOSYSTEM_OK;
}
