#ifndef HYR_BROADPHASE_H
#define HYR_BROADPHASE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_BROADPHASE_MAX_COLLIDERS 256u
#define HYR_BROADPHASE_MAX_PAIRS 32640u

typedef enum HyrBroadphaseStatus {
    HYR_BROADPHASE_OK = 0,
    HYR_BROADPHASE_INVALID,
    HYR_BROADPHASE_CAPACITY,
    HYR_BROADPHASE_NOT_FOUND,
    HYR_BROADPHASE_EXISTS,
    HYR_BROADPHASE_STALE,
    HYR_BROADPHASE_BUFFER_SMALL
} HyrBroadphaseStatus;

typedef struct HyrAabb2 {
    int32_t min_x_q16;
    int32_t min_y_q16;
    int32_t max_x_q16;
    int32_t max_y_q16;
} HyrAabb2;

typedef struct HyrBroadphaseCollider {
    uint32_t entity_id;
    uint32_t generation;
    uint32_t category_bits;
    uint32_t mask_bits;
    HyrAabb2 bounds;
    uint8_t active;
    uint8_t reserved[3];
} HyrBroadphaseCollider;

typedef struct HyrBroadphasePair {
    uint32_t first_entity_id;
    uint32_t first_generation;
    uint32_t second_entity_id;
    uint32_t second_generation;
} HyrBroadphasePair;

typedef struct HyrBroadphaseWorld {
    HyrBroadphaseCollider colliders[HYR_BROADPHASE_MAX_COLLIDERS];
    uint32_t active_count;
    uint8_t initialized;
    uint8_t reserved[3];
} HyrBroadphaseWorld;

HyrBroadphaseStatus hyr_broadphase_init(HyrBroadphaseWorld *world);
HyrBroadphaseStatus hyr_broadphase_add(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation,
    HyrAabb2 bounds, uint32_t category_bits, uint32_t mask_bits);
HyrBroadphaseStatus hyr_broadphase_update(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation,
    HyrAabb2 bounds);
HyrBroadphaseStatus hyr_broadphase_set_filter(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation,
    uint32_t category_bits, uint32_t mask_bits);
HyrBroadphaseStatus hyr_broadphase_remove(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation);
HyrBroadphaseStatus hyr_broadphase_build_pairs(
    const HyrBroadphaseWorld *world, HyrBroadphasePair *pairs,
    size_t capacity, size_t *required_pairs);
HyrBroadphaseStatus hyr_broadphase_query(
    const HyrBroadphaseWorld *world, HyrAabb2 bounds,
    uint32_t category_bits, uint32_t mask_bits,
    uint32_t *entity_ids, size_t capacity, size_t *required_ids);
HyrBroadphaseStatus hyr_broadphase_get(
    const HyrBroadphaseWorld *world, uint32_t entity_id,
    HyrBroadphaseCollider *out_collider);

#ifdef __cplusplus
}
#endif
#endif
