#ifndef HYR_PARTICLES_H
#define HYR_PARTICLES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_PARTICLE_MAX_CAPACITY 1024u

typedef enum HyrParticleStatus {
    HYR_PARTICLE_OK = 0,
    HYR_PARTICLE_INVALID,
    HYR_PARTICLE_CAPACITY,
    HYR_PARTICLE_OVERFLOW,
    HYR_PARTICLE_BUFFER_SMALL
} HyrParticleStatus;

typedef struct HyrParticleConfig {
    int32_t origin_x_q16;
    int32_t origin_y_q16;
    int32_t origin_jitter_x_q16;
    int32_t origin_jitter_y_q16;
    int32_t velocity_x_min_q16;
    int32_t velocity_x_max_q16;
    int32_t velocity_y_min_q16;
    int32_t velocity_y_max_q16;
    int32_t gravity_x_q16;
    int32_t gravity_y_q16;
    int32_t size_min_q16;
    int32_t size_max_q16;
    uint32_t lifetime_min_ticks;
    uint32_t lifetime_max_ticks;
    uint32_t color_argb;
    int16_t layer;
    uint16_t reserved;
} HyrParticleConfig;

typedef struct HyrParticle {
    int32_t x_q16;
    int32_t y_q16;
    int32_t velocity_x_q16;
    int32_t velocity_y_q16;
    int32_t gravity_x_q16;
    int32_t gravity_y_q16;
    int32_t size_q16;
    uint64_t sequence;
    uint32_t age_ticks;
    uint32_t lifetime_ticks;
    uint32_t color_argb;
    int16_t layer;
    uint8_t active;
    uint8_t reserved;
} HyrParticle;

typedef struct HyrParticleDraw {
    int32_t x_q16;
    int32_t y_q16;
    int32_t size_q16;
    uint64_t sequence;
    uint32_t color_argb;
    int16_t layer;
    uint16_t reserved;
} HyrParticleDraw;

typedef struct HyrParticleSystem {
    HyrParticle particles[HYR_PARTICLE_MAX_CAPACITY];
    uint64_t random_state;
    uint64_t next_sequence;
    uint64_t tick;
    uint32_t tick_hz;
    uint32_t active_count;
    uint8_t initialized;
    uint8_t reserved[3];
} HyrParticleSystem;

HyrParticleStatus hyr_particles_init(
    HyrParticleSystem *system, uint32_t tick_hz, uint64_t seed);
HyrParticleStatus hyr_particles_emit(
    HyrParticleSystem *system, const HyrParticleConfig *config, uint32_t count);
HyrParticleStatus hyr_particles_step(HyrParticleSystem *system, uint32_t ticks);
HyrParticleStatus hyr_particles_build_draw_list(
    const HyrParticleSystem *system, HyrParticleDraw *draws,
    size_t capacity, size_t *required);
void hyr_particles_clear(HyrParticleSystem *system);

#ifdef __cplusplus
}
#endif
#endif
