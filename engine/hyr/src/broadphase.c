#include "hyr/hyr_broadphase.h"

#include <string.h>

typedef struct SweepEntry {
    uint16_t slot;
    uint16_t reserved;
} SweepEntry;

static int world_valid(const HyrBroadphaseWorld *world) {
    return world != NULL && world->initialized == 1u &&
        world->active_count <= HYR_BROADPHASE_MAX_COLLIDERS;
}

static int bounds_valid(HyrAabb2 bounds) {
    return bounds.min_x_q16 < bounds.max_x_q16 &&
        bounds.min_y_q16 < bounds.max_y_q16;
}

static int boxes_overlap(HyrAabb2 left, HyrAabb2 right) {
    return left.min_x_q16 < right.max_x_q16 &&
        left.max_x_q16 > right.min_x_q16 &&
        left.min_y_q16 < right.max_y_q16 &&
        left.max_y_q16 > right.min_y_q16;
}

static int filters_match(
    const HyrBroadphaseCollider *left, const HyrBroadphaseCollider *right) {
    return (left->mask_bits & right->category_bits) != 0u &&
        (right->mask_bits & left->category_bits) != 0u;
}

static int find_slot(
    const HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t *out_slot) {
    for (uint32_t i = 0u; i < HYR_BROADPHASE_MAX_COLLIDERS; ++i) {
        const HyrBroadphaseCollider *collider = &world->colliders[i];
        if (collider->active == 1u && collider->entity_id == entity_id) {
            *out_slot = i;
            return 1;
        }
    }
    return 0;
}

HyrBroadphaseStatus hyr_broadphase_init(HyrBroadphaseWorld *world) {
    if (world == NULL) return HYR_BROADPHASE_INVALID;
    memset(world, 0, sizeof(*world));
    world->initialized = 1u;
    return HYR_BROADPHASE_OK;
}

HyrBroadphaseStatus hyr_broadphase_add(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation,
    HyrAabb2 bounds, uint32_t category_bits, uint32_t mask_bits) {
    if (!world_valid(world) || entity_id == 0u || generation == 0u ||
        !bounds_valid(bounds) || category_bits == 0u || mask_bits == 0u) {
        return HYR_BROADPHASE_INVALID;
    }
    uint32_t existing = 0u;
    if (find_slot(world, entity_id, &existing)) return HYR_BROADPHASE_EXISTS;
    if (world->active_count >= HYR_BROADPHASE_MAX_COLLIDERS) {
        return HYR_BROADPHASE_CAPACITY;
    }
    for (uint32_t i = 0u; i < HYR_BROADPHASE_MAX_COLLIDERS; ++i) {
        HyrBroadphaseCollider *collider = &world->colliders[i];
        if (collider->active != 0u) continue;
        *collider = (HyrBroadphaseCollider){
            entity_id, generation, category_bits, mask_bits,
            bounds, 1u, {0u, 0u, 0u}
        };
        ++world->active_count;
        return HYR_BROADPHASE_OK;
    }
    return HYR_BROADPHASE_CAPACITY;
}

HyrBroadphaseStatus hyr_broadphase_update(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation,
    HyrAabb2 bounds) {
    if (!world_valid(world) || entity_id == 0u || generation == 0u ||
        !bounds_valid(bounds)) return HYR_BROADPHASE_INVALID;
    uint32_t slot = 0u;
    if (!find_slot(world, entity_id, &slot)) return HYR_BROADPHASE_NOT_FOUND;
    HyrBroadphaseCollider *collider = &world->colliders[slot];
    if (collider->generation != generation) return HYR_BROADPHASE_STALE;
    collider->bounds = bounds;
    return HYR_BROADPHASE_OK;
}

HyrBroadphaseStatus hyr_broadphase_set_filter(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation,
    uint32_t category_bits, uint32_t mask_bits) {
    if (!world_valid(world) || entity_id == 0u || generation == 0u ||
        category_bits == 0u || mask_bits == 0u) return HYR_BROADPHASE_INVALID;
    uint32_t slot = 0u;
    if (!find_slot(world, entity_id, &slot)) return HYR_BROADPHASE_NOT_FOUND;
    HyrBroadphaseCollider *collider = &world->colliders[slot];
    if (collider->generation != generation) return HYR_BROADPHASE_STALE;
    collider->category_bits = category_bits;
    collider->mask_bits = mask_bits;
    return HYR_BROADPHASE_OK;
}

HyrBroadphaseStatus hyr_broadphase_remove(
    HyrBroadphaseWorld *world, uint32_t entity_id, uint32_t generation) {
    if (!world_valid(world) || entity_id == 0u || generation == 0u) {
        return HYR_BROADPHASE_INVALID;
    }
    uint32_t slot = 0u;
    if (!find_slot(world, entity_id, &slot)) return HYR_BROADPHASE_NOT_FOUND;
    HyrBroadphaseCollider *collider = &world->colliders[slot];
    if (collider->generation != generation) return HYR_BROADPHASE_STALE;
    memset(collider, 0, sizeof(*collider));
    --world->active_count;
    return HYR_BROADPHASE_OK;
}

static int sweep_before(
    const HyrBroadphaseCollider *left, const HyrBroadphaseCollider *right) {
    if (left->bounds.min_x_q16 != right->bounds.min_x_q16) {
        return left->bounds.min_x_q16 < right->bounds.min_x_q16;
    }
    if (left->entity_id != right->entity_id) return left->entity_id < right->entity_id;
    return left->generation < right->generation;
}

static uint32_t collect_order(
    const HyrBroadphaseWorld *world, SweepEntry order[HYR_BROADPHASE_MAX_COLLIDERS]) {
    uint32_t count = 0u;
    for (uint32_t slot = 0u; slot < HYR_BROADPHASE_MAX_COLLIDERS; ++slot) {
        const HyrBroadphaseCollider *collider = &world->colliders[slot];
        if (collider->active != 1u) continue;
        order[count++] = (SweepEntry){(uint16_t)slot, 0u};
    }
    for (uint32_t i = 1u; i < count; ++i) {
        const SweepEntry value = order[i];
        const HyrBroadphaseCollider *value_collider =
            &world->colliders[value.slot];
        uint32_t position = i;
        while (position > 0u) {
            const HyrBroadphaseCollider *previous =
                &world->colliders[order[position - 1u].slot];
            if (!sweep_before(value_collider, previous)) break;
            order[position] = order[position - 1u];
            --position;
        }
        order[position] = value;
    }
    return count;
}

static int pair_candidate(
    const HyrBroadphaseCollider *left, const HyrBroadphaseCollider *right) {
    return right->bounds.min_x_q16 < left->bounds.max_x_q16 &&
        left->bounds.min_y_q16 < right->bounds.max_y_q16 &&
        left->bounds.max_y_q16 > right->bounds.min_y_q16 &&
        filters_match(left, right);
}

static HyrBroadphasePair make_pair(
    const HyrBroadphaseCollider *left, const HyrBroadphaseCollider *right) {
    if (left->entity_id < right->entity_id ||
        (left->entity_id == right->entity_id && left->generation <= right->generation)) {
        return (HyrBroadphasePair){
            left->entity_id, left->generation,
            right->entity_id, right->generation
        };
    }
    return (HyrBroadphasePair){
        right->entity_id, right->generation,
        left->entity_id, left->generation
    };
}

HyrBroadphaseStatus hyr_broadphase_build_pairs(
    const HyrBroadphaseWorld *world, HyrBroadphasePair *pairs,
    size_t capacity, size_t *required_pairs) {
    SweepEntry order[HYR_BROADPHASE_MAX_COLLIDERS];
    uint32_t count;
    size_t required = 0u;
    if (!world_valid(world) || required_pairs == NULL ||
        (pairs == NULL && capacity != 0u)) return HYR_BROADPHASE_INVALID;
    count = collect_order(world, order);
    for (uint32_t i = 0u; i < count; ++i) {
        const HyrBroadphaseCollider *left = &world->colliders[order[i].slot];
        for (uint32_t j = i + 1u; j < count; ++j) {
            const HyrBroadphaseCollider *right = &world->colliders[order[j].slot];
            if (right->bounds.min_x_q16 >= left->bounds.max_x_q16) break;
            if (pair_candidate(left, right)) ++required;
        }
    }
    *required_pairs = required;
    if (required > capacity || (required != 0u && pairs == NULL)) {
        return HYR_BROADPHASE_BUFFER_SMALL;
    }
    size_t write = 0u;
    for (uint32_t i = 0u; i < count; ++i) {
        const HyrBroadphaseCollider *left = &world->colliders[order[i].slot];
        for (uint32_t j = i + 1u; j < count; ++j) {
            const HyrBroadphaseCollider *right = &world->colliders[order[j].slot];
            if (right->bounds.min_x_q16 >= left->bounds.max_x_q16) break;
            if (pair_candidate(left, right)) pairs[write++] = make_pair(left, right);
        }
    }
    return write == required ? HYR_BROADPHASE_OK : HYR_BROADPHASE_INVALID;
}

HyrBroadphaseStatus hyr_broadphase_query(
    const HyrBroadphaseWorld *world, HyrAabb2 bounds,
    uint32_t category_bits, uint32_t mask_bits,
    uint32_t *entity_ids, size_t capacity, size_t *required_ids) {
    if (!world_valid(world) || !bounds_valid(bounds) || category_bits == 0u ||
        mask_bits == 0u || required_ids == NULL ||
        (entity_ids == NULL && capacity != 0u)) return HYR_BROADPHASE_INVALID;
    uint32_t results[HYR_BROADPHASE_MAX_COLLIDERS];
    size_t count = 0u;
    for (uint32_t i = 0u; i < HYR_BROADPHASE_MAX_COLLIDERS; ++i) {
        const HyrBroadphaseCollider *collider = &world->colliders[i];
        if (collider->active != 1u || !boxes_overlap(bounds, collider->bounds)) continue;
        if ((mask_bits & collider->category_bits) == 0u ||
            (collider->mask_bits & category_bits) == 0u) continue;
        results[count++] = collider->entity_id;
    }
    for (size_t i = 1u; i < count; ++i) {
        const uint32_t value = results[i];
        size_t position = i;
        while (position > 0u && value < results[position - 1u]) {
            results[position] = results[position - 1u];
            --position;
        }
        results[position] = value;
    }
    *required_ids = count;
    if (count > capacity || (count != 0u && entity_ids == NULL)) {
        return HYR_BROADPHASE_BUFFER_SMALL;
    }
    if (count != 0u) memcpy(entity_ids, results, count * sizeof(results[0]));
    return HYR_BROADPHASE_OK;
}

HyrBroadphaseStatus hyr_broadphase_get(
    const HyrBroadphaseWorld *world, uint32_t entity_id,
    HyrBroadphaseCollider *out_collider) {
    if (!world_valid(world) || entity_id == 0u || out_collider == NULL) {
        return HYR_BROADPHASE_INVALID;
    }
    uint32_t slot = 0u;
    if (!find_slot(world, entity_id, &slot)) return HYR_BROADPHASE_NOT_FOUND;
    *out_collider = world->colliders[slot];
    return HYR_BROADPHASE_OK;
}
