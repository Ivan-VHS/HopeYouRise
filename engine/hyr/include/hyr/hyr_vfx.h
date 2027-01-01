#ifndef HYR_VFX_H
#define HYR_VFX_H

#include "hyr/hyr_particles.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_VFX_MAX_EMITTERS 16u
#define HYR_VFX_MAX_EMIT_PER_TICK 128u
#define HYR_VFX_PROVIDER_ABI_VERSION 1u

typedef enum HyrVfxStatus {
    HYR_VFX_OK = 0,
    HYR_VFX_INVALID,
    HYR_VFX_CAPACITY,
    HYR_VFX_STALE,
    HYR_VFX_NOT_FOUND,
    HYR_VFX_OVERFLOW,
    HYR_VFX_BUFFER_SMALL,
    HYR_VFX_PROVIDER_FAILED
} HyrVfxStatus;

typedef enum HyrVfxShape {
    HYR_VFX_SHAPE_POINT = 0,
    HYR_VFX_SHAPE_RECTANGLE,
    HYR_VFX_SHAPE_LINE_X,
    HYR_VFX_SHAPE_LINE_Y,
    HYR_VFX_SHAPE_CIRCLE
} HyrVfxShape;

typedef enum HyrVfxEventKind {
    HYR_VFX_EVENT_EMITTED = 1,
    HYR_VFX_EVENT_EXPIRED,
    HYR_VFX_EVENT_DROPPED
} HyrVfxEventKind;

typedef struct HyrVfxEmitterHandle {
    uint32_t index;
    uint32_t generation;
} HyrVfxEmitterHandle;

typedef struct HyrVfxEmitterConfig {
    HyrParticleConfig particle;
    uint32_t particles_per_second_q16;
    int32_t width_q16;
    int32_t height_q16;
    int32_t radius_q16;
    uint8_t shape;
    uint8_t enabled;
    uint16_t reserved;
} HyrVfxEmitterConfig;

typedef struct HyrVfxEmitter {
    HyrVfxEmitterConfig config;
    uint64_t rate_remainder;
    uint32_t rate_accumulator_q16;
    uint32_t generation;
    uint8_t active;
    uint8_t reserved[3];
} HyrVfxEmitter;

typedef struct HyrVfxEvent {
    uint64_t tick;
    uint64_t sequence;
    HyrVfxEmitterHandle emitter;
    uint32_t kind;
    uint32_t count;
} HyrVfxEvent;

typedef void (*HyrVfxEventCallback)(void *user, const HyrVfxEvent *event);

/* Optional host/render-provider seam. No provider is attached or called by
 * default. The provider receives an immutable, sorted draw-list snapshot. */
typedef int (*HyrVfxDrawProvider)(
    void *user, const HyrParticleDraw *draws, size_t count, uint64_t tick);

typedef struct HyrVfxProviderDesc {
    uint32_t abi_version;
    uint32_t capability_flags;
    HyrVfxDrawProvider submit;
    void *user;
    uint8_t enabled;
    uint8_t reserved[7];
} HyrVfxProviderDesc;

typedef struct HyrVfxSystem {
    HyrParticleSystem particles;
    HyrVfxEmitter emitters[HYR_VFX_MAX_EMITTERS];
    uint64_t shape_random_state;
    uint64_t next_event_sequence;
    HyrVfxEventCallback callback;
    void *callback_user;
    HyrVfxProviderDesc provider;
    uint32_t dropped_particles;
    uint8_t initialized;
    uint8_t dispatching;
    uint8_t reserved[2];
} HyrVfxSystem;

typedef struct HyrVfxInfo {
    uint64_t tick;
    uint32_t active_particles;
    uint32_t active_emitters;
    uint32_t dropped_particles;
    uint8_t provider_attached;
    uint8_t provider_enabled;
    uint8_t reserved[2];
} HyrVfxInfo;

HyrVfxStatus hyr_vfx_init(HyrVfxSystem *system, uint32_t tick_hz, uint64_t seed);
HyrVfxStatus hyr_vfx_set_callback(
    HyrVfxSystem *system, HyrVfxEventCallback callback, void *user);
HyrVfxStatus hyr_vfx_provider_attach(
    HyrVfxSystem *system, const HyrVfxProviderDesc *provider);
HyrVfxStatus hyr_vfx_provider_enable(HyrVfxSystem *system, int enabled);
HyrVfxStatus hyr_vfx_provider_submit(HyrVfxSystem *system);
HyrVfxStatus hyr_vfx_emitter_create(
    HyrVfxSystem *system, const HyrVfxEmitterConfig *config,
    HyrVfxEmitterHandle *out_handle);
HyrVfxStatus hyr_vfx_emitter_update(
    HyrVfxSystem *system, HyrVfxEmitterHandle handle,
    const HyrVfxEmitterConfig *config);
HyrVfxStatus hyr_vfx_emitter_set_enabled(
    HyrVfxSystem *system, HyrVfxEmitterHandle handle, int enabled);
HyrVfxStatus hyr_vfx_emitter_destroy(
    HyrVfxSystem *system, HyrVfxEmitterHandle handle);
HyrVfxStatus hyr_vfx_emit_burst(
    HyrVfxSystem *system, const HyrVfxEmitterConfig *config, uint32_t count);
HyrVfxStatus hyr_vfx_step(HyrVfxSystem *system, uint32_t ticks);
HyrVfxStatus hyr_vfx_build_draw_list(
    const HyrVfxSystem *system, HyrParticleDraw *draws,
    size_t capacity, size_t *required);
HyrVfxStatus hyr_vfx_get_info(const HyrVfxSystem *system, HyrVfxInfo *out_info);
void hyr_vfx_clear(HyrVfxSystem *system);

/* Register as a HYR system-graph callback. The scheduler tick must match the
 * VFX clock; zero means success and non-zero means scheduler failure. */
int hyr_vfx_system_callback(void *user, uint64_t tick);

#ifdef __cplusplus
}
#endif
#endif
