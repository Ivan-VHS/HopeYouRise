#include "hyr/hyr_render_graph.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static HyrRenderGraphResource resource(uint32_t id, uint32_t flags) {
    HyrRenderGraphResource value;
    memset(&value, 0, sizeof value);
    value.id = id;
    value.width = 1280u;
    value.height = 720u;
    value.format = HYR_RG_FORMAT_RGBA16_FLOAT;
    value.samples = 1u;
    value.usage = HYR_RG_USAGE_SAMPLED | HYR_RG_USAGE_STORAGE |
        HYR_RG_USAGE_COLOR_ATTACHMENT | HYR_RG_USAGE_TRANSFER_SRC |
        HYR_RG_USAGE_TRANSFER_DST;
    value.flags = flags;
    return value;
}

static HyrRenderGraphPass pass(uint32_t id, HyrRenderGraphPassKind kind,
    uint64_t reads, uint64_t writes) {
    HyrRenderGraphPass value;
    memset(&value, 0, sizeof value);
    value.id = id;
    value.kind = (uint8_t)kind;
    value.stage = HYR_RG_STAGE_CUSTOM;
    value.reads = reads;
    value.writes = writes;
    return value;
}

static void test_orders_hazards_and_transient_aliasing(void) {
    HyrRenderGraphResource resources[4] = {
        resource(1u, HYR_RG_RESOURCE_TRANSIENT),
        resource(2u, HYR_RG_RESOURCE_TRANSIENT),
        resource(3u, HYR_RG_RESOURCE_TRANSIENT),
        resource(4u, HYR_RG_RESOURCE_EXPORTED)
    };
    HyrRenderGraphPass passes[4] = {
        pass(10u, HYR_RG_PASS_GRAPHICS, 0u, UINT64_C(1) << 0u),
        pass(20u, HYR_RG_PASS_COMPUTE, UINT64_C(1) << 0u, UINT64_C(1) << 1u),
        pass(30u, HYR_RG_PASS_COMPUTE, UINT64_C(1) << 1u, UINT64_C(1) << 2u),
        pass(40u, HYR_RG_PASS_GRAPHICS, UINT64_C(1) << 2u, UINT64_C(1) << 3u)
    };
    HyrRenderGraph graph = {resources, 4u, passes, 4u};
    HyrRenderGraphPlan plan;
    const uint64_t caps = HYR_RG_CAP_GRAPHICS | HYR_RG_CAP_COMPUTE |
        HYR_RG_CAP_ASYNC_COMPUTE;
    passes[1].flags = HYR_RG_PASS_ASYNC_COMPUTE;
    assert(hyr_render_graph_compile(&graph, caps, &plan) == HYR_RG_OK);
    assert(plan.pass_count == 4u);
    assert(plan.pass_order[0] == 0u && plan.pass_order[1] == 1u &&
        plan.pass_order[2] == 2u && plan.pass_order[3] == 3u);
    assert((plan.dependency_masks[1] & UINT64_C(1)) != 0u);
    assert(plan.barrier_count >= 3u);
    assert(plan.barriers[0].source_queue == HYR_RG_QUEUE_GRAPHICS);
    assert(plan.barriers[0].destination_queue == HYR_RG_QUEUE_ASYNC_COMPUTE);
    assert(plan.resource_lifetimes[0].first_order == 0u);
    assert(plan.resource_lifetimes[0].last_order == 1u);
    assert(plan.resource_lifetimes[2].first_order == 2u);
    assert(plan.resource_lifetimes[2].last_order == 3u);
    assert(plan.resource_lifetimes[0].alias_slot == plan.resource_lifetimes[2].alias_slot);
    assert(plan.resource_lifetimes[3].alias_slot == HYR_RG_NO_ALIAS);
    assert(plan.transient_slot_count == 2u);
}

static void test_explicit_dependencies_reorder_deterministically(void) {
    HyrRenderGraphPass passes[3] = {
        pass(1u, HYR_RG_PASS_GRAPHICS, 0u, 0u),
        pass(2u, HYR_RG_PASS_GRAPHICS, 0u, 0u),
        pass(3u, HYR_RG_PASS_GRAPHICS, 0u, 0u)
    };
    HyrRenderGraph graph = {NULL, 0u, passes, 3u};
    HyrRenderGraphPlan plan;
    passes[0].depends_on = UINT64_C(1) << 1u;
    passes[2].depends_on = UINT64_C(1) << 1u;
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_GRAPHICS, &plan) == HYR_RG_OK);
    assert(plan.pass_order[0] == 1u && plan.pass_order[1] == 0u &&
        plan.pass_order[2] == 2u);
}

static void test_explicit_dependency_can_order_writer_before_reader(void) {
    HyrRenderGraphResource r = resource(101u, HYR_RG_RESOURCE_TRANSIENT);
    HyrRenderGraphPass passes[2] = {
        pass(1u, HYR_RG_PASS_COMPUTE, UINT64_C(1), 0u),
        pass(2u, HYR_RG_PASS_COMPUTE, 0u, UINT64_C(1))
    };
    HyrRenderGraph graph = {&r, 1u, passes, 2u};
    HyrRenderGraphPlan plan;
    passes[0].depends_on = UINT64_C(1) << 1u;
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_COMPUTE, &plan) == HYR_RG_OK);
    assert(plan.pass_order[0] == 1u && plan.pass_order[1] == 0u);
    assert(plan.barrier_count == 1u);
    assert(plan.barriers[0].source_pass == 1u && plan.barriers[0].destination_pass == 0u);
}

static void test_rejects_read_before_write_and_feedback(void) {
    HyrRenderGraphResource r = resource(1u, HYR_RG_RESOURCE_TRANSIENT);
    HyrRenderGraphPass p = pass(1u, HYR_RG_PASS_COMPUTE, UINT64_C(1), 0u);
    HyrRenderGraph graph = {&r, 1u, &p, 1u};
    HyrRenderGraphPlan plan;
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_COMPUTE, &plan) ==
        HYR_RG_READ_BEFORE_WRITE);
    r.flags |= HYR_RG_RESOURCE_INITIALIZED;
    p.writes = UINT64_C(1);
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_COMPUTE, &plan) == HYR_RG_INVALID);
}

static void test_rejects_cycles_and_unsupported_features(void) {
    HyrRenderGraphPass passes[2] = {
        pass(1u, HYR_RG_PASS_GRAPHICS, 0u, 0u),
        pass(2u, HYR_RG_PASS_COMPUTE, 0u, 0u)
    };
    HyrRenderGraph graph = {NULL, 0u, passes, 2u};
    HyrRenderGraphPlan plan;
    passes[0].depends_on = UINT64_C(1) << 1u;
    passes[1].depends_on = UINT64_C(1) << 0u;
    assert(hyr_render_graph_compile(&graph,
        HYR_RG_CAP_GRAPHICS | HYR_RG_CAP_COMPUTE, &plan) == HYR_RG_CYCLE);
    passes[0].depends_on = 0u;
    passes[1].depends_on = 0u;
    passes[1].flags = HYR_RG_PASS_ASYNC_COMPUTE;
    assert(hyr_render_graph_compile(&graph,
        HYR_RG_CAP_GRAPHICS | HYR_RG_CAP_COMPUTE, &plan) == HYR_RG_UNSUPPORTED);
    passes[1].flags = 0u;
    passes[1].required_capabilities = HYR_RG_CAP_RAY_TRACING;
    assert(hyr_render_graph_compile(&graph,
        HYR_RG_CAP_GRAPHICS | HYR_RG_CAP_COMPUTE, &plan) == HYR_RG_UNSUPPORTED);
}

static void test_rejects_invalid_queue_and_resource_usage(void) {
    HyrRenderGraphResource r = resource(1u, HYR_RG_RESOURCE_TRANSIENT);
    HyrRenderGraphPass p = pass(1u, HYR_RG_PASS_TRANSFER, 0u, UINT64_C(1));
    HyrRenderGraph graph = {&r, 1u, &p, 1u};
    HyrRenderGraphPlan plan;
    r.usage &= ~(uint32_t)HYR_RG_USAGE_TRANSFER_DST;
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_TRANSFER, &plan) == HYR_RG_INVALID);
    r.usage |= HYR_RG_USAGE_TRANSFER_DST;
    p.flags = HYR_RG_PASS_ASYNC_COMPUTE;
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_TRANSFER, &plan) == HYR_RG_INVALID);
}

static void test_imported_resources_start_with_external_transition(void) {
    HyrRenderGraphResource r = resource(77u,
        HYR_RG_RESOURCE_IMPORTED | HYR_RG_RESOURCE_INITIALIZED);
    HyrRenderGraphPass p = pass(88u, HYR_RG_PASS_GRAPHICS, UINT64_C(1), 0u);
    HyrRenderGraph graph = {&r, 1u, &p, 1u};
    HyrRenderGraphPlan plan;
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_GRAPHICS, &plan) == HYR_RG_OK);
    assert(plan.barrier_count == 1u);
    assert(plan.barriers[0].source_pass == HYR_RG_NO_PASS);
    assert(plan.barriers[0].source_queue == HYR_RG_QUEUE_EXTERNAL);
    assert(plan.barriers[0].destination_queue == HYR_RG_QUEUE_GRAPHICS);
    assert(plan.barriers[0].destination_access == HYR_RG_ACCESS_READ);
    assert(plan.resource_lifetimes[0].alias_slot == HYR_RG_NO_ALIAS);
}

static void test_rejects_exported_transient_and_preserves_output_on_error(void) {
    HyrRenderGraphResource r = resource(9u,
        HYR_RG_RESOURCE_TRANSIENT | HYR_RG_RESOURCE_EXPORTED);
    HyrRenderGraphPass p = pass(9u, HYR_RG_PASS_GRAPHICS, 0u, UINT64_C(1));
    HyrRenderGraph graph = {&r, 1u, &p, 1u};
    HyrRenderGraphPlan plan, before;
    memset(&plan, 0xA5, sizeof plan);
    memcpy(&before, &plan, sizeof before);
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_GRAPHICS, &plan) == HYR_RG_INVALID);
    assert(memcmp(&plan, &before, sizeof plan) == 0);
}

static void test_supports_the_full_64_resource_mask(void) {
    HyrRenderGraphResource resources[HYR_RG_MAX_RESOURCES];
    HyrRenderGraphPass p = pass(900u, HYR_RG_PASS_COMPUTE, 0u, UINT64_C(1) << 63u);
    HyrRenderGraph graph = {resources, HYR_RG_MAX_RESOURCES, &p, 1u};
    HyrRenderGraphPlan plan;
    size_t index;
    for (index = 0u; index < HYR_RG_MAX_RESOURCES; ++index) {
        resources[index] = resource((uint32_t)index + 1u, HYR_RG_RESOURCE_TRANSIENT);
    }
    assert(hyr_render_graph_compile(&graph, HYR_RG_CAP_COMPUTE, &plan) == HYR_RG_OK);
    assert(plan.resource_lifetimes[63].first_order == 0u);
    assert(plan.resource_lifetimes[63].alias_slot == 0u);
    assert(plan.resource_lifetimes[0].first_order == UINT16_MAX);
}

static void test_reports_precise_status_names(void) {
    assert(strcmp(hyr_render_graph_status_string(HYR_RG_OK), "ok") == 0);
    assert(strcmp(hyr_render_graph_status_string(HYR_RG_CYCLE),
        "render graph contains a dependency cycle") == 0);
}

int main(void) {
    test_orders_hazards_and_transient_aliasing();
    test_explicit_dependencies_reorder_deterministically();
    test_explicit_dependency_can_order_writer_before_reader();
    test_rejects_read_before_write_and_feedback();
    test_rejects_cycles_and_unsupported_features();
    test_rejects_invalid_queue_and_resource_usage();
    test_imported_resources_start_with_external_transition();
    test_rejects_exported_transient_and_preserves_output_on_error();
    test_supports_the_full_64_resource_mask();
    test_reports_precise_status_names();
    puts("HYR render graph tests: PASS");
    return 0;
}
