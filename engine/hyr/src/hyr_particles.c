#include "hyr/hyr_particles.h"

#include <limits.h>
#include <string.h>

static int particles_valid(const HyrParticleSystem *system) {
    return system != NULL && system->initialized == 1u &&
        system->tick_hz != 0u;
}

static uint64_t random_next(uint64_t *state) {
    uint64_t value = *state;
    value ^= value >> 12u;
    value ^= value << 25u;
    value ^= value >> 27u;
    *state = value;
    return value * UINT64_C(2685821657736338717);
}

static int32_t random_range(uint64_t *state, int32_t minimum, int32_t maximum) {
    const uint64_t span = (uint64_t)((int64_t)maximum - (int64_t)minimum) + 1u;
    const uint64_t offset = random_next(state) % span;
    return (int32_t)((int64_t)minimum + (int64_t)offset);
}

static int range_valid(int32_t minimum, int32_t maximum) {
    return minimum <= maximum;
}

static int config_valid(const HyrParticleConfig *config) {
    if (config == NULL || config->origin_jitter_x_q16 < 0 ||
        config->origin_jitter_y_q16 < 0 || config->size_min_q16 <= 0 ||
        config->lifetime_min_ticks == 0u ||
        config->lifetime_min_ticks > config->lifetime_max_ticks ||
        config->lifetime_max_ticks > (uint32_t)INT32_MAX || config->reserved != 0u) return 0;
    return range_valid(config->velocity_x_min_q16, config->velocity_x_max_q16) &&
        range_valid(config->velocity_y_min_q16, config->velocity_y_max_q16) &&
        range_valid(config->size_min_q16, config->size_max_q16);
}

HyrParticleStatus hyr_particles_init(
    HyrParticleSystem *system, uint32_t tick_hz, uint64_t seed) {
    if (system == NULL || tick_hz == 0u) return HYR_PARTICLE_INVALID;
    memset(system, 0, sizeof(*system));
    system->tick_hz = tick_hz;
    system->random_state = seed == 0u ? UINT64_C(0x9e3779b97f4a7c15) : seed;
    system->next_sequence = 1u;
    system->initialized = 1u;
    return HYR_PARTICLE_OK;
}

HyrParticleStatus hyr_particles_emit(
    HyrParticleSystem *system, const HyrParticleConfig *config, uint32_t count) {
    if (!particles_valid(system) || !config_valid(config)) return HYR_PARTICLE_INVALID;
    if (count == 0u) return HYR_PARTICLE_OK;
    if (count > HYR_PARTICLE_MAX_CAPACITY - system->active_count ||
        count > UINT64_MAX - system->next_sequence) return HYR_PARTICLE_CAPACITY;
    uint32_t free_count = 0u;
    for (uint32_t i = 0u; i < HYR_PARTICLE_MAX_CAPACITY; ++i) {
        if (system->particles[i].active == 0u) ++free_count;
    }
    if (free_count < count) return HYR_PARTICLE_CAPACITY;
    const int64_t origin_left = (int64_t)config->origin_x_q16 - config->origin_jitter_x_q16;
    const int64_t origin_right = (int64_t)config->origin_x_q16 + config->origin_jitter_x_q16;
    const int64_t origin_top = (int64_t)config->origin_y_q16 - config->origin_jitter_y_q16;
    const int64_t origin_bottom = (int64_t)config->origin_y_q16 + config->origin_jitter_y_q16;
    if (origin_left < INT32_MIN || origin_right > INT32_MAX ||
        origin_top < INT32_MIN || origin_bottom > INT32_MAX) return HYR_PARTICLE_OVERFLOW;

    uint64_t rng = system->random_state;
    uint64_t sequence = system->next_sequence;
    for (uint32_t created = 0u; created < count; ++created) {
        uint32_t slot = 0u;
        while (slot < HYR_PARTICLE_MAX_CAPACITY && system->particles[slot].active != 0u) ++slot;
        if (slot >= HYR_PARTICLE_MAX_CAPACITY) return HYR_PARTICLE_CAPACITY;
        HyrParticle particle = {0};
        particle.x_q16 = random_range(&rng, (int32_t)origin_left, (int32_t)origin_right);
        particle.y_q16 = random_range(&rng, (int32_t)origin_top, (int32_t)origin_bottom);
        particle.velocity_x_q16 = random_range(&rng, config->velocity_x_min_q16, config->velocity_x_max_q16);
        particle.velocity_y_q16 = random_range(&rng, config->velocity_y_min_q16, config->velocity_y_max_q16);
        particle.gravity_x_q16 = config->gravity_x_q16;
        particle.gravity_y_q16 = config->gravity_y_q16;
        particle.size_q16 = random_range(&rng, config->size_min_q16, config->size_max_q16);
        particle.lifetime_ticks = (uint32_t)random_range(&rng,
            (int32_t)config->lifetime_min_ticks, (int32_t)config->lifetime_max_ticks);
        particle.color_argb = config->color_argb;
        particle.layer = config->layer;
        particle.sequence = sequence++;
        particle.active = 1u;
        system->particles[slot] = particle;
    }
    system->random_state = rng;
    system->next_sequence = sequence;
    system->active_count += count;
    return HYR_PARTICLE_OK;
}

static int checked_i32(int64_t value) {
    return value >= INT32_MIN && value <= INT32_MAX;
}

static int particle_next_state(
    const HyrParticle *particle, uint32_t tick_hz,
    int32_t *x, int32_t *y, int32_t *vx, int32_t *vy) {
    const int64_t next_vx = (int64_t)particle->velocity_x_q16 +
        (int64_t)particle->gravity_x_q16 / tick_hz;
    const int64_t next_vy = (int64_t)particle->velocity_y_q16 +
        (int64_t)particle->gravity_y_q16 / tick_hz;
    if (!checked_i32(next_vx) || !checked_i32(next_vy)) return 0;
    const int64_t next_x = (int64_t)particle->x_q16 + next_vx / tick_hz;
    const int64_t next_y = (int64_t)particle->y_q16 + next_vy / tick_hz;
    if (!checked_i32(next_x) || !checked_i32(next_y)) return 0;
    *x = (int32_t)next_x;
    *y = (int32_t)next_y;
    *vx = (int32_t)next_vx;
    *vy = (int32_t)next_vy;
    return 1;
}

HyrParticleStatus hyr_particles_step(HyrParticleSystem *system, uint32_t ticks) {
    if (!particles_valid(system) || ticks > 4096u) return HYR_PARTICLE_INVALID;
    if (ticks == 0u) return HYR_PARTICLE_OK;
    if (system->tick > UINT64_MAX - ticks) return HYR_PARTICLE_OVERFLOW;
    HyrParticleSystem next = *system;
    for (uint32_t step = 0u; step < ticks; ++step) {
        for (uint32_t i = 0u; i < HYR_PARTICLE_MAX_CAPACITY; ++i) {
            const HyrParticle *particle = &next.particles[i];
            if (particle->active == 0u || particle->age_ticks + 1u >= particle->lifetime_ticks) continue;
            int32_t x = 0, y = 0, vx = 0, vy = 0;
            if (!particle_next_state(particle, next.tick_hz, &x, &y, &vx, &vy)) {
                return HYR_PARTICLE_OVERFLOW;
            }
        }
        for (uint32_t i = 0u; i < HYR_PARTICLE_MAX_CAPACITY; ++i) {
            HyrParticle *particle = &next.particles[i];
            if (particle->active == 0u) continue;
            if (particle->age_ticks + 1u >= particle->lifetime_ticks) {
                particle->active = 0u;
                --next.active_count;
                continue;
            }
            int32_t x = 0, y = 0, vx = 0, vy = 0;
            (void)particle_next_state(particle, next.tick_hz, &x, &y, &vx, &vy);
            particle->x_q16 = x;
            particle->y_q16 = y;
            particle->velocity_x_q16 = vx;
            particle->velocity_y_q16 = vy;
            ++particle->age_ticks;
        }
        ++next.tick;
    }
    *system = next;
    return HYR_PARTICLE_OK;
}

static int draw_before(const HyrParticleDraw *left, const HyrParticleDraw *right) {
    if (left->layer != right->layer) return left->layer < right->layer;
    return left->sequence < right->sequence;
}

HyrParticleStatus hyr_particles_build_draw_list(
    const HyrParticleSystem *system, HyrParticleDraw *draws,
    size_t capacity, size_t *required) {
    if (!particles_valid(system) || required == NULL || (draws == NULL && capacity != 0u)) {
        return HYR_PARTICLE_INVALID;
    }
    *required = system->active_count;
    if (capacity < system->active_count || (system->active_count != 0u && draws == NULL)) {
        return HYR_PARTICLE_BUFFER_SMALL;
    }
    size_t count = 0u;
    for (uint32_t i = 0u; i < HYR_PARTICLE_MAX_CAPACITY; ++i) {
        const HyrParticle *particle = &system->particles[i];
        if (particle->active != 1u) continue;
        draws[count++] = (HyrParticleDraw){
            particle->x_q16, particle->y_q16, particle->size_q16,
            particle->sequence, particle->color_argb, particle->layer, 0u
        };
    }
    for (size_t i = 1u; i < count; ++i) {
        const HyrParticleDraw value = draws[i];
        size_t position = i;
        while (position > 0u && draw_before(&value, &draws[position - 1u])) {
            draws[position] = draws[position - 1u];
            --position;
        }
        draws[position] = value;
    }
    return HYR_PARTICLE_OK;
}

void hyr_particles_clear(HyrParticleSystem *system) {
    if (system == NULL || system->initialized != 1u) return;
    memset(system->particles, 0, sizeof(system->particles));
    system->active_count = 0u;
}

