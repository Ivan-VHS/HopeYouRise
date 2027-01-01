#include "hyr/hyr_framework_suite.h"
#include "hyr/hyr_klini.h"
#include "hyr/hyr_novell.h"
#include "hyr/hyr_ope_n.h"
#include "hyr/hyr_uuux.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct CallbackState {
    uint32_t calls;
    uint32_t expected_type;
    HyrCallbackHub *hub;
    HyrCallbackToken nested_token;
    HyrFrameworkStatus nested_status;
    int fail;
} CallbackState;

static int event_callback(void *user, const HyrEvent *event) {
    CallbackState *state = (CallbackState *)user;
    if (state == NULL || event == NULL || event->type_id != state->expected_type) return 1;
    ++state->calls;
    if (state->hub != NULL) {
        state->nested_status = hyr_callback_subscribe(
            state->hub, 90u, 901u, event_callback, state, &state->nested_token);
    }
    return state->fail;
}

typedef struct SystemState {
    uint32_t calls;
    uint64_t last_tick;
} SystemState;

static int system_callback(void *user, uint64_t tick) {
    SystemState *state = (SystemState *)user;
    if (state == NULL) return 1;
    ++state->calls;
    state->last_tick = tick;
    return 0;
}

static void test_j_callback(void) {
    HyrCallbackHub hub;
    HyrCallbackToken token;
    HyrCallbackReport report;
    CallbackState state = {0u, 77u, &hub, {0u, 0u}, HYR_FRAMEWORK_OK, 0};
    HyrEvent event = {0};
    event.type_id = 77u;
    event.tick = 3u;

    assert(hyr_callback_hub_init(&hub) == HYR_FRAMEWORK_OK);
    assert(hyr_callback_subscribe(&hub, 12u, 77u, event_callback, &state, &token)
        == HYR_FRAMEWORK_OK);
    assert(hyr_callback_dispatch(&hub, &event, &report) == HYR_FRAMEWORK_OK);
    assert(report.delivered == 1u && report.failed_owner_id == 0u);
    assert(state.calls == 1u && state.nested_status == HYR_FRAMEWORK_BUSY);
    assert(hyr_callback_unsubscribe(&hub, token) == HYR_FRAMEWORK_OK);
    assert(hyr_callback_unsubscribe(&hub, token) == HYR_FRAMEWORK_STALE);
    assert(hyr_callback_dispatch(&hub, &event, &report) == HYR_FRAMEWORK_OK);
    assert(report.delivered == 0u);
}


typedef struct CallbackOrderState {
    uint32_t *values;
    uint32_t *count;
    uint32_t value;
} CallbackOrderState;

static int callback_order(void *user, const HyrEvent *event) {
    CallbackOrderState *state = (CallbackOrderState *)user;
    if (state == NULL || event == NULL || event->type_id != 79u) return 1;
    state->values[(*state->count)++] = state->value;
    return 0;
}

static void test_j_callback_reused_slot_keeps_registration_order(void) {
    HyrCallbackHub hub;
    HyrCallbackToken first;
    HyrCallbackToken second;
    HyrCallbackToken third;
    HyrCallbackReport report;
    uint32_t values[2] = {0u, 0u};
    uint32_t count = 0u;
    CallbackOrderState states[3] = {
        {values, &count, 1u}, {values, &count, 2u}, {values, &count, 3u}
    };
    HyrEvent event = {0};
    event.type_id = 79u;

    assert(hyr_callback_hub_init(&hub) == HYR_FRAMEWORK_OK);
    assert(hyr_callback_subscribe(&hub, 1u, 79u, callback_order, &states[0], &first)
        == HYR_FRAMEWORK_OK);
    assert(hyr_callback_subscribe(&hub, 2u, 79u, callback_order, &states[1], &second)
        == HYR_FRAMEWORK_OK);
    assert(hyr_callback_unsubscribe(&hub, first) == HYR_FRAMEWORK_OK);
    assert(hyr_callback_subscribe(&hub, 3u, 79u, callback_order, &states[2], &third)
        == HYR_FRAMEWORK_OK);
    assert(hyr_callback_dispatch(&hub, &event, &report) == HYR_FRAMEWORK_OK);
    assert(report.delivered == 2u && count == 2u);
    assert(values[0] == 2u && values[1] == 3u);
}

static void test_codehh_diagnostics(void) {
    HyrDiagnosticQueue queue;
    HyrDiagnostic diagnostic = {0};
    HyrDiagnostic readback;
    assert(hyr_diagnostic_queue_init(&queue) == HYR_FRAMEWORK_OK);
    diagnostic.tick = 8u;
    diagnostic.code_id = 1007u;
    diagnostic.subsystem_id = 4u;
    diagnostic.severity = HYR_DIAGNOSTIC_ERROR;
    diagnostic.detail_a = 11u;
    assert(hyr_diagnostic_push(&queue, diagnostic) == HYR_FRAMEWORK_OK);
    assert(hyr_diagnostic_peek(&queue, 0u, &readback) == HYR_FRAMEWORK_OK);
    assert(readback.sequence == 1u && readback.code_id == 1007u);
    for (uint32_t i = 1u; i < HYR_DIAGNOSTIC_CAPACITY; ++i) {
        diagnostic.code_id = 1007u + i;
        assert(hyr_diagnostic_push(&queue, diagnostic) == HYR_FRAMEWORK_OK);
    }
    assert(hyr_diagnostic_pending(&queue) == HYR_DIAGNOSTIC_CAPACITY);
    assert(hyr_diagnostic_push(&queue, diagnostic) == HYR_FRAMEWORK_CAPACITY);
    assert(hyr_diagnostic_pop(&queue, &readback) == HYR_FRAMEWORK_OK);
    assert(readback.sequence == 1u);
    assert(hyr_diagnostic_push(&queue, diagnostic) == HYR_FRAMEWORK_OK);
    assert(hyr_diagnostic_peek(&queue, HYR_DIAGNOSTIC_CAPACITY - 1u, &readback)
        == HYR_FRAMEWORK_OK);
    assert(readback.sequence == HYR_DIAGNOSTIC_CAPACITY + 1u);
}

static void test_next_gen_actual(void) {
    HyrCapabilityRegistry registry;
    HyrCapabilityReport report;
    assert(hyr_capability_registry_init(&registry) == HYR_FRAMEWORK_OK);
    assert(hyr_capability_register(&registry, (HyrCapabilityDesc){
        1u, 0u, HYR_CAPABILITY_COMPLETE, {0u, 0u, 0u}
    }) == HYR_FRAMEWORK_OK);
    assert(hyr_capability_register(&registry, (HyrCapabilityDesc){
        2u, UINT64_C(1), HYR_CAPABILITY_COMPLETE, {0u, 0u, 0u}
    }) == HYR_FRAMEWORK_OK);
    assert(hyr_capability_evaluate(&registry, UINT64_C(2), &report) == HYR_FRAMEWORK_OK);
    assert(report.failing_capability_id == 0u && report.visited_mask == UINT64_C(3));
    assert(hyr_capability_register(&registry, (HyrCapabilityDesc){
        3u, UINT64_C(2), HYR_CAPABILITY_DECLARED | HYR_CAPABILITY_IMPLEMENTED,
        {0u, 0u, 0u}
    }) == HYR_FRAMEWORK_OK);
    assert(hyr_capability_evaluate(&registry, UINT64_C(4), &report)
        == HYR_FRAMEWORK_INCOMPLETE);
    assert(report.failing_capability_id == 3u);
    assert(report.missing_evidence == (HYR_CAPABILITY_TESTED | HYR_CAPABILITY_QUALIFIED));

    HyrCapabilityRegistry cyclic;
    assert(hyr_capability_registry_init(&cyclic) == HYR_FRAMEWORK_OK);
    assert(hyr_capability_register(&cyclic, (HyrCapabilityDesc){
        1u, UINT64_C(2), HYR_CAPABILITY_COMPLETE, {0u, 0u, 0u}
    }) == HYR_FRAMEWORK_OK);
    assert(hyr_capability_register(&cyclic, (HyrCapabilityDesc){
        2u, UINT64_C(1), HYR_CAPABILITY_COMPLETE, {0u, 0u, 0u}
    }) == HYR_FRAMEWORK_OK);
    assert(hyr_capability_evaluate(&cyclic, UINT64_C(1), &report)
        == HYR_FRAMEWORK_CYCLE);
    assert(report.failing_capability_id == 1u);
}

static void test_new_modern_beast(void) {
    HyrBeastMetrics metrics;
    const HyrBeastBudget budget = {16000000u, 8000000u, 1024u};
    assert(hyr_beast_metrics_init(&metrics, budget) == HYR_FRAMEWORK_OK);
    assert(hyr_beast_observe(&metrics, budget, (HyrBeastSample){12000000u, 9000000u, 2048u})
        == HYR_FRAMEWORK_OK);
    assert(hyr_beast_observe(&metrics, budget, (HyrBeastSample){20000000u, 0u, 512u})
        == HYR_FRAMEWORK_OK);
    assert(metrics.frame_count == 2u);
    assert(metrics.cpu_peak_ns == 20000000u);
    assert(metrics.gpu_peak_ns == 9000000u);
    assert(metrics.memory_peak_bytes == 2048u);
    assert(metrics.cpu_over_budget == 1u);
    assert(metrics.gpu_over_budget == 1u);
    assert(metrics.memory_over_budget == 1u);
}

static void test_passife_open(void) {
    HyrExtensionRegistry registry;
    HyrExtensionToken token;
    HyrExtensionReport report;
    CallbackState state = {0u, 88u, NULL, {0u, 0u}, HYR_FRAMEWORK_OK, 0};
    HyrEvent event = {0};
    event.type_id = 88u;

    assert(hyr_extension_registry_init(&registry) == HYR_FRAMEWORK_OK);
    HyrExtensionDesc extension = {
        21u, HYR_EXTENSION_ABI_MAJOR, HYR_EXTENSION_ABI_MINOR, 0u,
        UINT64_C(0x03), event_callback, &state
    };
    assert(hyr_extension_register(&registry, extension, UINT64_C(0x01), &token)
        == HYR_FRAMEWORK_CAPABILITY_DENIED);
    assert(hyr_extension_register(&registry, extension, UINT64_C(0x03), &token)
        == HYR_FRAMEWORK_OK);
    assert(hyr_extension_dispatch(&registry, &event, &report) == HYR_FRAMEWORK_OK);
    assert(report.called == 1u && state.calls == 1u);
    assert(hyr_extension_unregister(&registry, token) == HYR_FRAMEWORK_OK);
    assert(hyr_extension_unregister(&registry, token) == HYR_FRAMEWORK_STALE);
}

static void test_j_novell(void) {
    const HyrNovellNode nodes[] = {
        {10u, 2u, 0u, 0u, {
            {1u, 20u, UINT64_C(1), 0u, UINT64_C(2), 0u},
            {2u, 30u, 0u, UINT64_C(1), 0u, UINT64_C(2)},
            {0u, 0u, 0u, 0u, 0u, 0u},
            {0u, 0u, 0u, 0u, 0u, 0u}
        }},
        {20u, 0u, 1u, 0u, {{0u}}},
        {30u, 0u, 1u, 0u, {{0u}}}
    };
    const HyrNovellGraph graph = {nodes, 3u, 10u};
    HyrNovellState state;
    uint32_t choices[2] = {0u, 0u};
    size_t required = 0u;
    assert(hyr_novell_validate(&graph) == HYR_NOVELL_OK);
    assert(hyr_novell_start(&graph, 0u, &state) == HYR_NOVELL_OK);
    choices[0] = UINT32_C(0xaaaaaaaau);
    assert(hyr_novell_available_choices(&graph, &state, choices, 1u, &required)
        == HYR_NOVELL_BUFFER_SMALL);
    assert(required == 2u && choices[0] == UINT32_C(0xaaaaaaaau));
    assert(hyr_novell_start(&graph, UINT64_C(1), &state) == HYR_NOVELL_OK);
    assert(hyr_novell_available_choices(&graph, &state, choices, 2u, &required)
        == HYR_NOVELL_OK);
    assert(required == 1u && choices[0] == 1u);
    assert(hyr_novell_choose(&graph, &state, 2u) == HYR_NOVELL_LOCKED);
    assert(hyr_novell_choose(&graph, &state, 1u) == HYR_NOVELL_OK);
    assert(state.current_node_id == 20u && state.ended == 1u);
    assert(hyr_novell_choose(&graph, &state, 1u) == HYR_NOVELL_TERMINAL);
}

static void test_klini(void) {
    const HyrKliniCandidate candidates[] = {
        {9u, 1u, 50u, 1u, 1u, 4, 400u},
        {3u, 2u, 40u, 1u, 1u, 4, 100u},
        {2u, 1u, 30u, 2u, 1u, 4, 100u},
        {1u, 1u, 20u, 1u, 1u, 3, 10u}
    };
    const HyrKliniQuery query = {1u, 1u, 0u, 500u};
    HyrKliniResult result;
    assert(hyr_klini_select(&query, candidates, 4u, &result) == HYR_KLINI_OK);
    assert(result.entity_index == 3u && result.entity_generation == 2u);
    assert(result.interaction_id == 40u);
}

static void test_uuux(void) {
    HyrUuuxTree tree;
    HyrUuuxActivation activation;
    assert(hyr_uuux_tree_init(&tree) == HYR_UUUX_OK);
    assert(hyr_uuux_add_node(&tree, (HyrUuuxNode){
        1u, 0u, 101u, 0u, HYR_UUUX_ROLE_GROUP, HYR_UUUX_VISIBLE
    }) == HYR_UUUX_OK);
    assert(hyr_uuux_add_node(&tree, (HyrUuuxNode){
        2u, 1u, 102u, 2u, HYR_UUUX_ROLE_BUTTON,
        HYR_UUUX_VISIBLE | HYR_UUUX_ENABLED | HYR_UUUX_FOCUSABLE
    }) == HYR_UUUX_OK);
    assert(hyr_uuux_add_node(&tree, (HyrUuuxNode){
        3u, 1u, 103u, 1u, HYR_UUUX_ROLE_BUTTON,
        HYR_UUUX_VISIBLE | HYR_UUUX_ENABLED | HYR_UUUX_FOCUSABLE
    }) == HYR_UUUX_OK);
    assert(hyr_uuux_update_node(&tree, (HyrUuuxNode){
        1u, 3u, 101u, 0u, HYR_UUUX_ROLE_GROUP, HYR_UUUX_VISIBLE
    }) == HYR_UUUX_INVALID);
    assert(hyr_uuux_focus_first(&tree) == HYR_UUUX_OK);
    assert(tree.focused_node_id == 3u);
    assert(hyr_uuux_activate(&tree, &activation) == HYR_UUUX_OK);
    assert(activation.node_id == 3u && activation.label_id == 103u);
    assert(hyr_uuux_move_focus(&tree, 1) == HYR_UUUX_OK);
    assert(tree.focused_node_id == 2u);
    assert(hyr_uuux_update_node(&tree, (HyrUuuxNode){
        2u, 1u, 102u, 2u, HYR_UUUX_ROLE_BUTTON, HYR_UUUX_VISIBLE
    }) == HYR_UUUX_OK);
    assert(hyr_uuux_move_focus(&tree, 1) == HYR_UUUX_OK);
    assert(tree.focused_node_id == 3u);
}

static int failing_system_callback(void *user, uint64_t tick) {
    uint64_t *last_tick = (uint64_t *)user;
    if (last_tick == NULL) return 1;
    *last_tick = tick;
    return 1;
}

static void test_ope_n(void) {
    HyrOpeN pipeline;
    HyrOpeNReport report;
    SystemState state = {0u, 0u};
    assert(hyr_ope_n_init(&pipeline) == HYR_OPE_N_OK);
    assert(hyr_ope_n_run(&pipeline, 1u, &report) == HYR_OPE_N_NOT_BUILT);
    assert(hyr_ope_n_register(&pipeline, (HyrSystemDesc){
        10u, 0u, 0u, {0u}, system_callback, &state,
        HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u
    }) == HYR_OPE_N_OK);
    assert(hyr_ope_n_build(&pipeline) == HYR_OPE_N_OK);
    assert(hyr_ope_n_run(&pipeline, 4u, &report) == HYR_OPE_N_OK);
    assert(report.tick == 4u && state.calls == 1u && state.last_tick == 4u);
    assert(hyr_ope_n_run(&pipeline, 4u, &report) == HYR_OPE_N_TICK_ORDER);
    assert(hyr_ope_n_run(&pipeline, 5u, &report) == HYR_OPE_N_OK);
    assert(state.calls == 2u);

    HyrOpeN failing;
    uint64_t failed_tick = 0u;
    assert(hyr_ope_n_init(&failing) == HYR_OPE_N_OK);
    assert(hyr_ope_n_register(&failing, (HyrSystemDesc){
        99u, 0u, 0u, {0u}, failing_system_callback, &failed_tick,
        HYR_SYSTEM_PHASE_SIMULATION, 0u, 0u
    }) == HYR_OPE_N_OK);
    assert(hyr_ope_n_build(&failing) == HYR_OPE_N_OK);
    assert(hyr_ope_n_run(&failing, 9u, &report) == HYR_OPE_N_PIPELINE_FAILED);
    assert(failed_tick == 9u && report.systems.failed_system_id == 99u);
    assert(hyr_ope_n_run(&failing, 9u, &report) == HYR_OPE_N_TICK_ORDER);
}

int main(void) {
    test_j_callback();
    test_j_callback_reused_slot_keeps_registration_order();
    test_codehh_diagnostics();
    test_next_gen_actual();
    test_new_modern_beast();
    test_passife_open();
    test_j_novell();
    test_klini();
    test_uuux();
    test_ope_n();
    puts("HYR framework suite tests: PASS");
    return 0;
}
