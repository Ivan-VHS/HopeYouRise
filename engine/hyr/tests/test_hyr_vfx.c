#include "hyr/hyr_vfx.h"
#include "hyr/hyr_system_graph.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static HyrVfxEmitterConfig make_config(void)
{
    HyrVfxEmitterConfig config = {0};
    config.particle.velocity_x_min_q16 = 0;
    config.particle.velocity_x_max_q16 = 0;
    config.particle.velocity_y_min_q16 = 0;
    config.particle.velocity_y_max_q16 = 0;
    config.particle.size_min_q16 = 65536;
    config.particle.size_max_q16 = 65536;
    config.particle.lifetime_min_ticks = 4u;
    config.particle.lifetime_max_ticks = 4u;
    config.particle.color_argb = UINT32_C(0xffffcc00);
    config.shape = HYR_VFX_SHAPE_POINT;
    config.enabled = 1u;
    return config;
}

typedef struct CallbackProbe {
    HyrVfxSystem *system;
    HyrVfxEmitterConfig config;
    uint32_t emitted;
    uint32_t expired;
    uint32_t reentrant_status;
} CallbackProbe;

static void on_vfx_event(void *user, const HyrVfxEvent *event)
{
    CallbackProbe *probe = (CallbackProbe *)user;
    assert(probe != NULL && event != NULL);
    if (event->kind == HYR_VFX_EVENT_EMITTED) probe->emitted += event->count;
    if (event->kind == HYR_VFX_EVENT_EXPIRED) probe->expired += event->count;
    probe->reentrant_status = (uint32_t)hyr_vfx_emit_burst(
        probe->system, &probe->config, 1u);
}

static int passive_provider_calls;
static int passive_provider_result;

static int passive_provider(
    void *user, const HyrParticleDraw *draws, size_t count, uint64_t tick)
{
    (void)user;
    (void)tick;
    assert(draws != NULL || count == 0u);
    ++passive_provider_calls;
    return passive_provider_result;
}

static void test_burst_and_handles(void)
{
    HyrVfxSystem system;
    HyrVfxEmitterConfig config = make_config();
    HyrVfxEmitterHandle first;
    HyrVfxEmitterHandle second;
    HyrVfxInfo info;
    assert(hyr_vfx_init(&system, 60u, 42u) == HYR_VFX_OK);
    assert(hyr_vfx_emitter_create(&system, &config, &first) == HYR_VFX_OK);
    assert(hyr_vfx_emitter_set_enabled(&system, first, 0) == HYR_VFX_OK);
    assert(hyr_vfx_emit_burst(&system, &config, 8u) == HYR_VFX_OK);
    assert(hyr_vfx_get_info(&system, &info) == HYR_VFX_OK);
    assert(info.active_particles == 8u && info.active_emitters == 1u);
    assert(hyr_vfx_emitter_destroy(&system, first) == HYR_VFX_OK);
    assert(hyr_vfx_emitter_set_enabled(&system, first, 1) == HYR_VFX_STALE);
    assert(hyr_vfx_emitter_create(&system, &config, &second) == HYR_VFX_OK);
    assert(second.index == first.index && second.generation != first.generation);
    assert(hyr_vfx_emitter_destroy(&system, first) == HYR_VFX_STALE);
    assert(hyr_vfx_step(&system, 4u) == HYR_VFX_OK);
    assert(hyr_vfx_get_info(&system, &info) == HYR_VFX_OK);
    assert(info.active_particles == 0u);
}

static void test_deterministic_stream_and_shapes(void)
{
    HyrVfxSystem left;
    HyrVfxSystem right;
    HyrVfxEmitterConfig config = make_config();
    config.particle.lifetime_min_ticks = 100u;
    config.particle.lifetime_max_ticks = 100u;
    config.shape = HYR_VFX_SHAPE_CIRCLE;
    config.radius_q16 = 3 * 65536;
    config.particle.origin_x_q16 = 7 * 65536;
    config.particle.origin_y_q16 = -2 * 65536;
    config.particles_per_second_q16 = 30u * 65536u;
    HyrVfxEmitterHandle handle_left;
    HyrVfxEmitterHandle handle_right;
    assert(hyr_vfx_init(&left, 60u, 1234u) == HYR_VFX_OK);
    assert(hyr_vfx_init(&right, 60u, 1234u) == HYR_VFX_OK);
    assert(hyr_vfx_emitter_create(&left, &config, &handle_left) == HYR_VFX_OK);
    assert(hyr_vfx_emitter_create(&right, &config, &handle_right) == HYR_VFX_OK);
    assert(hyr_vfx_step(&left, 12u) == HYR_VFX_OK);
    assert(hyr_vfx_step(&right, 12u) == HYR_VFX_OK);
    assert(left.particles.active_count == 6u);
    assert(right.particles.active_count == 6u);
    assert(memcmp(&left.particles, &right.particles, sizeof(left.particles)) == 0);
    for (uint32_t i = 0u; i < HYR_PARTICLE_MAX_CAPACITY; ++i) {
        const HyrParticle *particle = &left.particles.particles[i];
        if (particle->active == 0u) continue;
        const int64_t dx = (int64_t)particle->x_q16 - config.particle.origin_x_q16;
        const int64_t dy = (int64_t)particle->y_q16 - config.particle.origin_y_q16;
        assert(dx * dx + dy * dy <= (int64_t)config.radius_q16 * config.radius_q16);
    }
}

static void test_callback_commit_boundary(void)
{
    HyrVfxSystem system;
    HyrVfxEmitterConfig config = make_config();
    CallbackProbe probe = {0};
    assert(hyr_vfx_init(&system, 60u, 8u) == HYR_VFX_OK);
    probe.system = &system;
    probe.config = config;
    assert(hyr_vfx_set_callback(&system, on_vfx_event, &probe) == HYR_VFX_OK);
    assert(hyr_vfx_emit_burst(&system, &config, 2u) == HYR_VFX_OK);
    assert(probe.emitted == 2u);
    assert(probe.reentrant_status == HYR_VFX_INVALID);
    assert(system.particles.active_count == 2u);
    assert(hyr_vfx_step(&system, 4u) == HYR_VFX_OK);
    assert(probe.expired == 2u);
    assert(probe.reentrant_status == HYR_VFX_INVALID);
    assert(system.particles.active_count == 0u);
}

static void test_scheduler_adapter(void)
{
    HyrVfxSystem system;
    HyrVfxEmitterConfig config = make_config();
    HyrVfxEmitterHandle handle;
    HyrSystemPlan plan;
    HyrSystemRunReport report;
    assert(hyr_vfx_init(&system, 60u, 5u) == HYR_VFX_OK);
    config.particles_per_second_q16 = 60u * 65536u;
    assert(hyr_vfx_emitter_create(&system, &config, &handle) == HYR_VFX_OK);
    assert(hyr_system_plan_init(&plan) == HYR_SYSTEM_OK);
    HyrSystemDesc descriptor = {0};
    descriptor.system_id = 77u;
    descriptor.callback = hyr_vfx_system_callback;
    descriptor.user = &system;
    descriptor.phase = HYR_SYSTEM_PHASE_PRESENTATION;
    assert(hyr_system_register(&plan, descriptor) == HYR_SYSTEM_OK);
    assert(hyr_system_plan_build(&plan) == HYR_SYSTEM_OK);
    assert(hyr_system_plan_run(&plan, 0u, &report) == HYR_SYSTEM_OK);
    assert(system.particles.tick == 1u && system.particles.active_count == 1u);
    assert(hyr_system_plan_run(&plan, 1u, &report) == HYR_SYSTEM_OK);
    assert(system.particles.tick == 2u && system.particles.active_count == 2u);
    assert(hyr_system_plan_run(&plan, 4u, &report) == HYR_SYSTEM_CALLBACK_FAILED);
}

static void test_passive_provider(void)
{
    HyrVfxSystem system;
    HyrVfxEmitterConfig config = make_config();
    HyrVfxInfo info;
    assert(hyr_vfx_init(&system, 60u, 7u) == HYR_VFX_OK);
    assert(hyr_vfx_emit_burst(&system, &config, 2u) == HYR_VFX_OK);
    assert(hyr_vfx_provider_submit(&system) == HYR_VFX_NOT_FOUND);
    assert(passive_provider_calls == 0);
    const HyrVfxProviderDesc invalid_provider = {
        HYR_VFX_PROVIDER_ABI_VERSION, 0u, passive_provider, NULL, 1u, {0u}
    };
    assert(hyr_vfx_provider_attach(&system, &invalid_provider) == HYR_VFX_INVALID);
    const HyrVfxProviderDesc provider = {
        HYR_VFX_PROVIDER_ABI_VERSION, 0u, passive_provider, NULL, 0u, {0u}
    };
    assert(hyr_vfx_provider_attach(&system, &provider) == HYR_VFX_OK);
    assert(hyr_vfx_get_info(&system, &info) == HYR_VFX_OK);
    assert(info.provider_attached == 1u && info.provider_enabled == 0u);
    assert(hyr_vfx_provider_submit(&system) == HYR_VFX_NOT_FOUND);
    assert(passive_provider_calls == 0);
    assert(hyr_vfx_provider_enable(&system, 1) == HYR_VFX_OK);
    assert(hyr_vfx_provider_submit(&system) == HYR_VFX_OK);
    assert(passive_provider_calls == 1);
    passive_provider_result = 1;
    assert(hyr_vfx_provider_submit(&system) == HYR_VFX_PROVIDER_FAILED);
    assert(passive_provider_calls == 2);
    passive_provider_result = 0;
    assert(hyr_vfx_provider_enable(&system, 0) == HYR_VFX_OK);
    assert(hyr_vfx_provider_submit(&system) == HYR_VFX_NOT_FOUND);
    assert(passive_provider_calls == 2);
}

static void test_capacity_and_validation(void)
{
    HyrVfxSystem system;
    HyrVfxEmitterConfig config = make_config();
    assert(hyr_vfx_init(&system, 60u, 1u) == HYR_VFX_OK);
    assert(hyr_vfx_emit_burst(&system, &config, HYR_PARTICLE_MAX_CAPACITY) == HYR_VFX_OK);
    const HyrVfxSystem before = system;
    assert(hyr_vfx_emit_burst(&system, &config, 1u) == HYR_VFX_CAPACITY);
    assert(memcmp(&before, &system, sizeof(system)) == 0);
    config.shape = 99u;
    assert(hyr_vfx_emit_burst(&system, &config, 1u) == HYR_VFX_INVALID);
    assert(memcmp(&before, &system, sizeof(system)) == 0);
    assert(hyr_vfx_step(&system, 4097u) == HYR_VFX_INVALID);
}

static void test_draw_list_capacity_atomicity(void)
{
    HyrVfxSystem system;
    HyrVfxEmitterConfig config = make_config();
    HyrParticleDraw draws[3];
    size_t required = 0u;
    assert(hyr_vfx_init(&system, 60u, 3u) == HYR_VFX_OK);
    assert(hyr_vfx_emit_burst(&system, &config, 3u) == HYR_VFX_OK);
    memset(draws, 0x5a, sizeof(draws));
    assert(hyr_vfx_build_draw_list(&system, draws, 2u, &required) == HYR_VFX_BUFFER_SMALL);
    assert(required == 3u);
    assert(((const unsigned char *)&draws[0])[0] == 0x5au);
    assert(hyr_vfx_build_draw_list(&system, draws, 3u, &required) == HYR_VFX_OK);
    assert(required == 3u);
    assert(draws[0].sequence < draws[1].sequence);
}

int main(void)
{
    test_burst_and_handles();
    test_deterministic_stream_and_shapes();
    test_callback_commit_boundary();
    test_scheduler_adapter();
    test_passive_provider();
    test_capacity_and_validation();
    test_draw_list_capacity_atomicity();
    puts("HYR VFX regression tests: PASS");
    return 0;
}
