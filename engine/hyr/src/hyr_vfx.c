#include "hyr/hyr_vfx.h"

#include <limits.h>
#include <string.h>

static int system_valid(const HyrVfxSystem *system)
{
    return system != NULL && system->initialized == 1u &&
        system->particles.initialized == 1u &&
        system->particles.tick_hz != 0u &&
        system->particles.active_count <= HYR_PARTICLE_MAX_CAPACITY;
}

static uint64_t random_next(uint64_t *state)
{
    uint64_t value = *state;
    value ^= value >> 12u;
    value ^= value << 25u;
    value ^= value >> 27u;
    *state = value;
    return value * UINT64_C(2685821657736338717);
}

static int range_valid(int32_t minimum, int32_t maximum)
{
    return minimum <= maximum;
}

static int config_valid(const HyrVfxEmitterConfig *config)
{
    if (config == NULL || config->shape > HYR_VFX_SHAPE_CIRCLE ||
        config->enabled > 1u || config->reserved != 0u ||
        config->width_q16 < 0 || config->height_q16 < 0 ||
        config->radius_q16 < 0 || config->particle.origin_jitter_x_q16 < 0 ||
        config->particle.origin_jitter_y_q16 < 0 ||
        config->particle.size_min_q16 <= 0 ||
        config->particle.size_min_q16 > config->particle.size_max_q16 ||
        config->particle.lifetime_min_ticks == 0u ||
        config->particle.lifetime_min_ticks > config->particle.lifetime_max_ticks ||
        config->particle.lifetime_max_ticks > (uint32_t)INT32_MAX ||
        config->particle.reserved != 0u) {
        return 0;
    }
    return range_valid(config->particle.velocity_x_min_q16,
                       config->particle.velocity_x_max_q16) &&
        range_valid(config->particle.velocity_y_min_q16,
                    config->particle.velocity_y_max_q16);
}

static HyrVfxStatus particle_status(HyrParticleStatus status)
{
    switch (status) {
    case HYR_PARTICLE_OK: return HYR_VFX_OK;
    case HYR_PARTICLE_INVALID: return HYR_VFX_INVALID;
    case HYR_PARTICLE_CAPACITY: return HYR_VFX_CAPACITY;
    case HYR_PARTICLE_OVERFLOW: return HYR_VFX_OVERFLOW;
    case HYR_PARTICLE_BUFFER_SMALL: return HYR_VFX_BUFFER_SMALL;
    default: return HYR_VFX_INVALID;
    }
}

static HyrVfxStatus emit_shaped(
    HyrVfxSystem *system, const HyrVfxEmitterConfig *config,
    uint32_t count, uint64_t *shape_state)
{
    /* Values stay just inside the unit circle, so fixed-point rounding cannot
       move a generated point outside the authored radius. */
    static const int16_t directions[16][2] = {
        {32767,0},{30272,12539},{23169,23169},{12539,30272},
        {0,32767},{-12539,30272},{-23169,23169},{-30272,12539},
        {-32767,0},{-30272,-12539},{-23169,-23169},{-12539,-30272},
        {0,-32767},{12539,-30272},{23169,-23169},{30272,-12539}
    };
    HyrParticleConfig particle = config->particle;
    if (count == 0u) return HYR_VFX_OK;
    if (count > HYR_PARTICLE_MAX_CAPACITY - system->particles.active_count) {
        return HYR_VFX_CAPACITY;
    }

    if (config->shape == HYR_VFX_SHAPE_POINT) {
        particle.origin_jitter_x_q16 = 0;
        particle.origin_jitter_y_q16 = 0;
        return particle_status(hyr_particles_emit(&system->particles, &particle, count));
    }
    if (config->shape == HYR_VFX_SHAPE_RECTANGLE) {
        particle.origin_jitter_x_q16 = config->width_q16 / 2;
        particle.origin_jitter_y_q16 = config->height_q16 / 2;
        return particle_status(hyr_particles_emit(&system->particles, &particle, count));
    }
    if (config->shape == HYR_VFX_SHAPE_LINE_X) {
        particle.origin_jitter_x_q16 = config->width_q16 / 2;
        particle.origin_jitter_y_q16 = 0;
        return particle_status(hyr_particles_emit(&system->particles, &particle, count));
    }
    if (config->shape == HYR_VFX_SHAPE_LINE_Y) {
        particle.origin_jitter_x_q16 = 0;
        particle.origin_jitter_y_q16 = config->height_q16 / 2;
        return particle_status(hyr_particles_emit(&system->particles, &particle, count));
    }

    particle.origin_jitter_x_q16 = 0;
    particle.origin_jitter_y_q16 = 0;
    for (uint32_t i = 0u; i < count; ++i) {
        const uint32_t direction = (uint32_t)(random_next(shape_state) & 15u);
        const int32_t radius = (int32_t)(random_next(shape_state) %
            ((uint64_t)(uint32_t)config->radius_q16 + 1u));
        const int64_t offset_x = (int64_t)radius * directions[direction][0] / 32767;
        const int64_t offset_y = (int64_t)radius * directions[direction][1] / 32767;
        const int64_t x = (int64_t)config->particle.origin_x_q16 + offset_x;
        const int64_t y = (int64_t)config->particle.origin_y_q16 + offset_y;
        if (x < INT32_MIN || x > INT32_MAX || y < INT32_MIN || y > INT32_MAX) {
            return HYR_VFX_OVERFLOW;
        }
        particle.origin_x_q16 = (int32_t)x;
        particle.origin_y_q16 = (int32_t)y;
        HyrParticleStatus status = hyr_particles_emit(&system->particles, &particle, 1u);
        if (status != HYR_PARTICLE_OK) return particle_status(status);
    }
    return HYR_VFX_OK;
}

static void dispatch_event(HyrVfxSystem *system, const HyrVfxEvent *event)
{
    if (system->callback == NULL) return;
    system->dispatching = 1u;
    system->callback(system->callback_user, event);
    system->dispatching = 0u;
}

HyrVfxStatus hyr_vfx_init(HyrVfxSystem *system, uint32_t tick_hz, uint64_t seed)
{
    if (system == NULL || tick_hz == 0u) return HYR_VFX_INVALID;
    memset(system, 0, sizeof(*system));
    if (hyr_particles_init(&system->particles, tick_hz, seed) != HYR_PARTICLE_OK) {
        return HYR_VFX_INVALID;
    }
    system->shape_random_state = seed == 0u
        ? UINT64_C(0xd1b54a32d192ed03) : (seed ^ UINT64_C(0xa0761d6478bd642f));
    if (system->shape_random_state == 0u) system->shape_random_state = 1u;
    system->next_event_sequence = 1u;
    system->initialized = 1u;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_set_callback(
    HyrVfxSystem *system, HyrVfxEventCallback callback, void *user)
{
    if (!system_valid(system) || system->dispatching != 0u) return HYR_VFX_INVALID;
    system->callback = callback;
    system->callback_user = user;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_provider_attach(
    HyrVfxSystem *system, const HyrVfxProviderDesc *provider)
{
    if (!system_valid(system) || system->dispatching != 0u || provider == NULL ||
        provider->abi_version != HYR_VFX_PROVIDER_ABI_VERSION ||
        provider->submit == NULL || provider->enabled != 0u) return HYR_VFX_INVALID;
    for (size_t i = 0u; i < sizeof(provider->reserved); ++i) {
        if (provider->reserved[i] != 0u) return HYR_VFX_INVALID;
    }
    system->provider = *provider;
    system->provider.enabled = 0u;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_provider_enable(HyrVfxSystem *system, int enabled)
{
    if (!system_valid(system) || system->dispatching != 0u ||
        (enabled != 0 && enabled != 1)) return HYR_VFX_INVALID;
    if (system->provider.submit == NULL) return HYR_VFX_NOT_FOUND;
    system->provider.enabled = (uint8_t)enabled;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_provider_submit(HyrVfxSystem *system)
{
    HyrParticleDraw draws[HYR_PARTICLE_MAX_CAPACITY];
    size_t required = 0u;
    if (!system_valid(system) || system->dispatching != 0u) return HYR_VFX_INVALID;
    if (system->provider.submit == NULL || system->provider.enabled == 0u) {
        return HYR_VFX_NOT_FOUND;
    }
    HyrParticleStatus status = hyr_particles_build_draw_list(
        &system->particles, draws, HYR_PARTICLE_MAX_CAPACITY, &required);
    if (status != HYR_PARTICLE_OK) return particle_status(status);
    system->dispatching = 1u;
    const int result = system->provider.submit(
        system->provider.user, draws, required, system->particles.tick);
    system->dispatching = 0u;
    return result == 0 ? HYR_VFX_OK : HYR_VFX_PROVIDER_FAILED;
}

HyrVfxStatus hyr_vfx_emitter_create(
    HyrVfxSystem *system, const HyrVfxEmitterConfig *config,
    HyrVfxEmitterHandle *out_handle)
{
    if (!system_valid(system) || system->dispatching != 0u ||
        !config_valid(config) || out_handle == NULL) return HYR_VFX_INVALID;
    for (uint32_t i = 0u; i < HYR_VFX_MAX_EMITTERS; ++i) {
        HyrVfxEmitter *emitter = &system->emitters[i];
        if (emitter->active != 0u) continue;
        if (emitter->generation == UINT32_MAX) continue;
        ++emitter->generation;
        if (emitter->generation == 0u) ++emitter->generation;
        emitter->config = *config;
        emitter->rate_remainder = 0u;
        emitter->rate_accumulator_q16 = 0u;
        emitter->active = 1u;
        *out_handle = (HyrVfxEmitterHandle){i, emitter->generation};
        return HYR_VFX_OK;
    }
    return HYR_VFX_CAPACITY;
}

static HyrVfxStatus resolve_emitter(
    HyrVfxSystem *system, HyrVfxEmitterHandle handle, HyrVfxEmitter **out)
{
    if (handle.index >= HYR_VFX_MAX_EMITTERS || handle.generation == 0u) {
        return HYR_VFX_INVALID;
    }
    HyrVfxEmitter *emitter = &system->emitters[handle.index];
    if (emitter->active != 1u || emitter->generation != handle.generation) {
        return HYR_VFX_STALE;
    }
    *out = emitter;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_emitter_update(
    HyrVfxSystem *system, HyrVfxEmitterHandle handle,
    const HyrVfxEmitterConfig *config)
{
    HyrVfxEmitter *emitter = NULL;
    if (!system_valid(system) || system->dispatching != 0u || !config_valid(config)) {
        return HYR_VFX_INVALID;
    }
    HyrVfxStatus status = resolve_emitter(system, handle, &emitter);
    if (status != HYR_VFX_OK) return status;
    emitter->config = *config;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_emitter_set_enabled(
    HyrVfxSystem *system, HyrVfxEmitterHandle handle, int enabled)
{
    HyrVfxEmitter *emitter = NULL;
    if (!system_valid(system) || system->dispatching != 0u ||
        (enabled != 0 && enabled != 1)) return HYR_VFX_INVALID;
    HyrVfxStatus status = resolve_emitter(system, handle, &emitter);
    if (status != HYR_VFX_OK) return status;
    emitter->config.enabled = (uint8_t)enabled;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_emitter_destroy(
    HyrVfxSystem *system, HyrVfxEmitterHandle handle)
{
    HyrVfxEmitter *emitter = NULL;
    if (!system_valid(system) || system->dispatching != 0u) return HYR_VFX_INVALID;
    HyrVfxStatus status = resolve_emitter(system, handle, &emitter);
    if (status != HYR_VFX_OK) return status;
    emitter->active = 0u;
    emitter->config.enabled = 0u;
    emitter->rate_accumulator_q16 = 0u;
    emitter->rate_remainder = 0u;
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_emit_burst(
    HyrVfxSystem *system, const HyrVfxEmitterConfig *config, uint32_t count)
{
    if (!system_valid(system) || system->dispatching != 0u ||
        !config_valid(config) || count > HYR_PARTICLE_MAX_CAPACITY) return HYR_VFX_INVALID;
    if (count != 0u && system->next_event_sequence == UINT64_MAX) return HYR_VFX_OVERFLOW;
    HyrVfxSystem staged = *system;
    HyrVfxStatus status = emit_shaped(&staged, config, count, &staged.shape_random_state);
    if (status != HYR_VFX_OK) return status;
    *system = staged;
    if (count != 0u) {
        HyrVfxEvent event = {
            system->particles.tick, system->next_event_sequence++,
            {UINT32_MAX, 0u}, HYR_VFX_EVENT_EMITTED, count
        };
        dispatch_event(system, &event);
    }
    return HYR_VFX_OK;
}

static void add_saturated_u32(uint32_t *value, uint64_t addition)
{
    if (addition > UINT32_MAX - *value) *value = UINT32_MAX;
    else *value += (uint32_t)addition;
}

HyrVfxStatus hyr_vfx_step(HyrVfxSystem *system, uint32_t ticks)
{
    if (!system_valid(system) || system->dispatching != 0u || ticks > 4096u) {
        return HYR_VFX_INVALID;
    }
    if (ticks == 0u) return HYR_VFX_OK;
    HyrVfxSystem staged = *system;
    uint64_t emitted_by_emitter[HYR_VFX_MAX_EMITTERS] = {0u};
    uint64_t expired_total = 0u;
    uint64_t dropped_total = 0u;

    for (uint32_t step = 0u; step < ticks; ++step) {
        const uint32_t before = staged.particles.active_count;
        uint32_t emitted = 0u;
        for (uint32_t i = 0u; i < HYR_VFX_MAX_EMITTERS; ++i) {
            HyrVfxEmitter *emitter = &staged.emitters[i];
            if (emitter->active != 1u || emitter->config.enabled == 0u ||
                emitter->config.particles_per_second_q16 == 0u) continue;
            const uint64_t numerator =
                (uint64_t)emitter->config.particles_per_second_q16 + emitter->rate_remainder;
            const uint64_t addition = numerator / staged.particles.tick_hz;
            emitter->rate_remainder = numerator % staged.particles.tick_hz;
            const uint64_t accumulated = (uint64_t)emitter->rate_accumulator_q16 + addition;
            uint64_t due = accumulated >> 16u;
            emitter->rate_accumulator_q16 = (uint32_t)(accumulated & UINT64_C(0xffff));
            if (due > HYR_VFX_MAX_EMIT_PER_TICK) {
                dropped_total += due - HYR_VFX_MAX_EMIT_PER_TICK;
                due = HYR_VFX_MAX_EMIT_PER_TICK;
            }
            if (due > HYR_PARTICLE_MAX_CAPACITY - staged.particles.active_count) {
                const uint64_t accepted = HYR_PARTICLE_MAX_CAPACITY - staged.particles.active_count;
                dropped_total += due - accepted;
                due = accepted;
            }
            if (due == 0u) continue;
            HyrVfxStatus status = emit_shaped(
                &staged, &emitter->config, (uint32_t)due, &staged.shape_random_state);
            if (status != HYR_VFX_OK) return status;
            emitted += (uint32_t)due;
            emitted_by_emitter[i] += due;
        }
        if (hyr_particles_step(&staged.particles, 1u) != HYR_PARTICLE_OK) {
            return HYR_VFX_OVERFLOW;
        }
        const uint32_t after = staged.particles.active_count;
        const uint32_t retained = before + emitted;
        if (retained > after) expired_total += retained - after;
    }

    size_t event_count = 0u;
    for (uint32_t i = 0u; i < HYR_VFX_MAX_EMITTERS; ++i) {
        if (emitted_by_emitter[i] != 0u) ++event_count;
    }
    if (expired_total != 0u) ++event_count;
    if (dropped_total != 0u) ++event_count;
    if (staged.next_event_sequence > UINT64_MAX - event_count) return HYR_VFX_OVERFLOW;

    add_saturated_u32(&staged.dropped_particles, dropped_total);
    *system = staged;
    for (uint32_t i = 0u; i < HYR_VFX_MAX_EMITTERS; ++i) {
        if (emitted_by_emitter[i] == 0u) continue;
        HyrVfxEvent event = {
            system->particles.tick, system->next_event_sequence++,
            {i, system->emitters[i].generation}, HYR_VFX_EVENT_EMITTED,
            (uint32_t)emitted_by_emitter[i]
        };
        dispatch_event(system, &event);
    }
    if (expired_total != 0u) {
        HyrVfxEvent event = {
            system->particles.tick, system->next_event_sequence++,
            {UINT32_MAX, 0u}, HYR_VFX_EVENT_EXPIRED,
            expired_total > UINT32_MAX ? UINT32_MAX : (uint32_t)expired_total
        };
        dispatch_event(system, &event);
    }
    if (dropped_total != 0u) {
        HyrVfxEvent event = {
            system->particles.tick, system->next_event_sequence++,
            {UINT32_MAX, 0u}, HYR_VFX_EVENT_DROPPED,
            dropped_total > UINT32_MAX ? UINT32_MAX : (uint32_t)dropped_total
        };
        dispatch_event(system, &event);
    }
    return HYR_VFX_OK;
}

HyrVfxStatus hyr_vfx_build_draw_list(
    const HyrVfxSystem *system, HyrParticleDraw *draws,
    size_t capacity, size_t *required)
{
    if (!system_valid(system)) return HYR_VFX_INVALID;
    HyrParticleStatus status = hyr_particles_build_draw_list(
        &system->particles, draws, capacity, required);
    return particle_status(status);
}

HyrVfxStatus hyr_vfx_get_info(const HyrVfxSystem *system, HyrVfxInfo *out_info)
{
    if (!system_valid(system) || out_info == NULL) return HYR_VFX_INVALID;
    uint32_t emitters = 0u;
    for (uint32_t i = 0u; i < HYR_VFX_MAX_EMITTERS; ++i) {
        if (system->emitters[i].active == 1u) ++emitters;
    }
    *out_info = (HyrVfxInfo){
        system->particles.tick, system->particles.active_count,
        emitters, system->dropped_particles,
        (uint8_t)(system->provider.submit != NULL),
        system->provider.enabled, {0u, 0u}
    };
    return HYR_VFX_OK;
}

void hyr_vfx_clear(HyrVfxSystem *system)
{
    if (!system_valid(system) || system->dispatching != 0u) return;
    hyr_particles_clear(&system->particles);
    for (uint32_t i = 0u; i < HYR_VFX_MAX_EMITTERS; ++i) {
        system->emitters[i].active = 0u;
        system->emitters[i].config.enabled = 0u;
        system->emitters[i].rate_accumulator_q16 = 0u;
        system->emitters[i].rate_remainder = 0u;
    }
    system->dropped_particles = 0u;
}

int hyr_vfx_system_callback(void *user, uint64_t tick)
{
    HyrVfxSystem *system = (HyrVfxSystem *)user;
    if (!system_valid(system) || system->particles.tick != tick) return 1;
    return hyr_vfx_step(system, 1u) == HYR_VFX_OK ? 0 : 1;
}
