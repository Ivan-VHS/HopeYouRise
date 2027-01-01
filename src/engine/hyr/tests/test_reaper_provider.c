#include "hyr/hyr_reaper_provider.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperEcosystemResponseV1 invoke_command(
    const ReaperEcosystemProviderDescriptorV1 *provider,
    const void *input,
    size_t input_bytes,
    void *output,
    size_t output_capacity
) {
    ReaperEcosystemRequestV1 request;
    ReaperEcosystemResponseV1 response;

    memset(&request, 0, sizeof(request));
    request.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.request_id = UINT64_C(1);
    request.capability = REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE;
    request.input = input;
    request.input_bytes = input_bytes;

    memset(&response, 0, sizeof(response));
    response.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    response.struct_size = (uint32_t)sizeof(response);
    response.output = output;
    response.output_capacity = output_capacity;

    assert(provider->invoke(provider->provider_context, &request, &response) == 0);
    return response;
}

static HyrReaperProviderResultV1 read_result(const void *output, size_t output_bytes) {
    HyrReaperProviderResultV1 result;
    assert(output != NULL);
    assert(output_bytes >= sizeof(result));
    (void)memcpy(&result, output, sizeof(result));
    assert(result.schema_version == HYR_REAPER_PROVIDER_SCHEMA_VERSION);
    return result;
}

static void test_real_hyr_provider(void) {
    HyrWorld world;
    HyrRollbackEntry rollback_entries[8];
    HyrReaperProviderContextV1 context;
    ReaperEcosystemProviderDescriptorV1 descriptor;
    unsigned char output[128U * 1024U];
    HyrReaperProviderWorldInitV1 init_command = {
        { HYR_REAPER_PROVIDER_SCHEMA_VERSION, HYR_REAPER_OP_WORLD_INIT },
        UINT64_C(77),
        60U,
        0U
    };
    ReaperEcosystemResponseV1 response;
    HyrReaperProviderResultV1 result;
    HyrHandle first;
    HyrHandle second;
    HyrTransform transform = {
        0, 0, HYR_Q16_ONE, HYR_Q16_ONE
    };
    HyrBody body = {
        HYR_Q16_ONE, HYR_Q16_ONE, UINT32_C(1), UINT32_C(1)
    };
    HyrSprite sprite = {
        .color = UINT32_C(0xffffffff),
        .width = 8,
        .height = 8,
        .layer = 0
    };
    HyrReaperProviderCommandHeaderV1 header;
    HyrReaperProviderRenderCommandsV1 render_command;
    HyrReaperProviderSimulationStepV1 step_command;
    HyrReaperProviderRollbackRestoreV1 restore_command;
    uint64_t saved_hash = 0U;
    uint64_t restored_hash = 0U;
    uint64_t saved_tick = 0U;

    memset(&world, 0, sizeof(world));
    memset(rollback_entries, 0, sizeof(rollback_entries));
    memset(&context, 0, sizeof(context));
    context.world = &world;
    context.rollback_entries = rollback_entries;
    context.rollback_capacity = sizeof(rollback_entries) / sizeof(rollback_entries[0]);

    memset(&descriptor, 0, sizeof(descriptor));
    assert(rpr_hope_you_rise_provider_v1(&context, &descriptor) == REAPER_ECOSYSTEM_OK);
    assert(descriptor.abi_version == REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION);
    assert(strcmp(descriptor.repository_id, "hope-you-rise") == 0);
    assert(descriptor.capabilities == REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE);
    assert(descriptor.allowed_effects == 0U);
    assert(descriptor.invoke != NULL);

    response = invoke_command(
        &descriptor, &init_command, sizeof(init_command),
        output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.operation == HYR_REAPER_OP_WORLD_INIT);
    assert(result.domain_status == HYR_OK);
    assert(world.world_id == UINT64_C(77));
    assert(context.rollback_ready == 1U);

    assert(hyr_entity_create(&world, &first) == HYR_OK);
    assert(hyr_transform_set(&world, first, transform) == HYR_OK);
    assert(hyr_body_set(&world, first, body) == HYR_OK);
    assert(hyr_sprite_set(&world, first, sprite) == HYR_OK);

    assert(hyr_entity_create(&world, &second) == HYR_OK);
    assert(hyr_transform_set(&world, second, transform) == HYR_OK);
    assert(hyr_body_set(&world, second, body) == HYR_OK);
    assert(hyr_sprite_set(&world, second, sprite) == HYR_OK);

    header.schema_version = HYR_REAPER_PROVIDER_SCHEMA_VERSION;
    header.operation = HYR_REAPER_OP_COLLISION_QUERY;
    response = invoke_command(
        &descriptor, &header, sizeof(header), output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_OK);
    assert(result.item_count == 1U);
    assert(result.required_count == 1U);
    assert(result.payload_bytes == sizeof(HyrPair));
    {
        HyrPair pair;
        (void)memcpy(&pair, output + sizeof(result), sizeof(pair));
        assert(pair.a == first.index);
        assert(pair.b == second.index);
    }

    render_command.header.schema_version = HYR_REAPER_PROVIDER_SCHEMA_VERSION;
    render_command.header.operation = HYR_REAPER_OP_RENDER_COMMANDS;
    render_command.camera = (HyrCamera){ 0, 0, HYR_Q16_ONE };
    render_command.reserved = 0U;
    response = invoke_command(
        &descriptor, &render_command, sizeof(render_command),
        output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_OK);
    assert(result.item_count == 2U);
    assert(result.payload_bytes == 2U * sizeof(HyrDrawCommand));

    step_command.header.schema_version = HYR_REAPER_PROVIDER_SCHEMA_VERSION;
    step_command.header.operation = HYR_REAPER_OP_SIMULATION_STEP;
    step_command.elapsed_ns = UINT64_C(16666667);
    step_command.max_steps = 1U;
    step_command.reserved = 0U;
    response = invoke_command(
        &descriptor, &step_command, sizeof(step_command),
        output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_OK);
    assert(result.payload_bytes == sizeof(HyrReport));
    assert(world.tick == 1U);
    saved_tick = world.tick;

    header.operation = HYR_REAPER_OP_WORLD_STATE_HASH;
    response = invoke_command(
        &descriptor, &header, sizeof(header), output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_OK);
    assert(result.payload_bytes == sizeof(saved_hash));
    (void)memcpy(&saved_hash, output + sizeof(result), sizeof(saved_hash));

    header.operation = HYR_REAPER_OP_ROLLBACK_CAPTURE;
    response = invoke_command(
        &descriptor, &header, sizeof(header), output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_OK);

    step_command.elapsed_ns = UINT64_C(33333334);
    response = invoke_command(
        &descriptor, &step_command, sizeof(step_command),
        output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_OK);
    assert(world.tick > saved_tick);

    restore_command.header.schema_version = HYR_REAPER_PROVIDER_SCHEMA_VERSION;
    restore_command.header.operation = HYR_REAPER_OP_ROLLBACK_RESTORE;
    restore_command.tick = saved_tick;
    response = invoke_command(
        &descriptor, &restore_command, sizeof(restore_command),
        output, sizeof(output)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_OK);
    assert(world.tick == saved_tick);
    assert(result.payload_bytes == sizeof(restored_hash));
    (void)memcpy(&restored_hash, output + sizeof(result), sizeof(restored_hash));
    assert(restored_hash == saved_hash);

    /* An undersized caller buffer gets a deterministic retry hint, not a partial list. */
    response = invoke_command(
        &descriptor, &render_command, sizeof(render_command),
        output, sizeof(HyrReaperProviderResultV1)
    );
    result = read_result(output, response.output_bytes);
    assert(result.domain_status == HYR_BUFFER_SMALL);
    assert(result.required_count == 2U);
    assert(result.payload_bytes == 0U);
}

static void test_initializer_rejects_invalid_context(void) {
    ReaperEcosystemProviderDescriptorV1 descriptor;
    HyrReaperProviderContextV1 context;

    memset(&descriptor, 0, sizeof(descriptor));
    memset(&context, 0, sizeof(context));
    assert(rpr_hope_you_rise_provider_v1(&context, &descriptor) ==
        REAPER_ECOSYSTEM_INVALID_ARGUMENT);

    context.rollback_capacity = 257U;
    context.world = &(HyrWorld){0};
    context.rollback_entries = &(HyrRollbackEntry){0};
    assert(rpr_hope_you_rise_provider_v1(&context, &descriptor) ==
        REAPER_ECOSYSTEM_INVALID_ARGUMENT);
}

int main(void) {
    test_initializer_rejects_invalid_context();
    test_real_hyr_provider();
    puts("HYR_REAPER_PROVIDER_V1:PASS");
    return 0;
}
