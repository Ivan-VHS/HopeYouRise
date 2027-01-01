#include "hyr/hyr_memory.h"

#include <string.h>

static int power_of_two(size_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int align_up(size_t value, size_t alignment, size_t *result)
{
    const size_t mask = alignment - 1u;
    if (!power_of_two(alignment) || result == NULL || value > SIZE_MAX - mask) return 0;
    *result = (value + mask) & ~mask;
    return 1;
}

HyrMemoryStatus hyr_linear_init(HyrLinearArena *arena, void *storage, size_t bytes)
{
    if (arena == NULL || storage == NULL || bytes == 0u) return HYR_MEMORY_INVALID;
    *arena = (HyrLinearArena){(uint8_t *)storage, bytes, 0u, 0u, 1u, 1u};
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_linear_alloc(HyrLinearArena *arena, size_t bytes, size_t alignment, void **out_memory)
{
    uintptr_t base;
    uintptr_t current;
    uintptr_t aligned;
    size_t offset;
    if (arena == NULL || arena->initialized != 1u || arena->memory == NULL ||
        out_memory == NULL || bytes == 0u || !power_of_two(alignment))
        return HYR_MEMORY_INVALID;
    base = (uintptr_t)arena->memory;
    if (arena->offset > arena->capacity || base > UINTPTR_MAX - arena->offset)
        return HYR_MEMORY_CAPACITY;
    current = base + arena->offset;
    if (current > UINTPTR_MAX - (uintptr_t)(alignment - 1u)) return HYR_MEMORY_CAPACITY;
    aligned = (current + (uintptr_t)(alignment - 1u)) & ~(uintptr_t)(alignment - 1u);
    if (aligned < base || aligned - base > (uintptr_t)SIZE_MAX) return HYR_MEMORY_CAPACITY;
    offset = (size_t)(aligned - base);
    if (offset > arena->capacity || bytes > arena->capacity - offset) return HYR_MEMORY_CAPACITY;
    offset += bytes;
    *out_memory = (void *)aligned;
    arena->offset = offset;
    if (offset > arena->high_water) arena->high_water = offset;
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_linear_reset(HyrLinearArena *arena)
{
    if (arena == NULL || arena->initialized != 1u) return HYR_MEMORY_INVALID;
    arena->offset = 0u;
    arena->generation = arena->generation == UINT64_MAX ? 1u : arena->generation + 1u;
    return HYR_MEMORY_OK;
}

size_t hyr_linear_remaining(const HyrLinearArena *arena)
{
    if (arena == NULL || arena->initialized != 1u || arena->offset > arena->capacity) return 0u;
    return arena->capacity - arena->offset;
}

HyrMemoryStatus hyr_pool_init(
    HyrPool *pool, void *storage, size_t storage_bytes, size_t block_size,
    size_t alignment, uint8_t *allocated_state, size_t state_bytes)
{
    size_t stride;
    size_t capacity;
    if (pool == NULL || storage == NULL || allocated_state == NULL || storage_bytes == 0u ||
        block_size < sizeof(uint32_t) || !power_of_two(alignment) ||
        !align_up(block_size, alignment, &stride) || stride == 0u)
        return HYR_MEMORY_INVALID;
    if (((uintptr_t)storage & (uintptr_t)(alignment - 1u)) != 0u)
        return HYR_MEMORY_ALIGNMENT;
    if ((uintptr_t)storage > UINTPTR_MAX - (uintptr_t)storage_bytes)
        return HYR_MEMORY_CAPACITY;
    capacity = storage_bytes / stride;
    if (capacity == 0u || capacity > (size_t)UINT32_MAX || state_bytes < capacity)
        return HYR_MEMORY_CAPACITY;
    memset(allocated_state, 0, capacity);
    *pool = (HyrPool){(uint8_t *)storage, allocated_state, storage_bytes, block_size,
        stride, alignment, capacity, capacity, 0u, 0u, 0u, 1u};
    for (size_t i = 0u; i < capacity; ++i) {
        const uint32_t next = i + 1u < capacity ? (uint32_t)(i + 1u) : UINT32_MAX;
        memcpy(pool->storage + i * stride, &next, sizeof(next));
    }
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_pool_alloc(HyrPool *pool, void **out_memory)
{
    uint32_t next;
    uint32_t index;
    if (pool == NULL || pool->initialized != 1u || out_memory == NULL) return HYR_MEMORY_INVALID;
    if (pool->free_head == UINT32_MAX || pool->free_count == 0u) return HYR_MEMORY_CAPACITY;
    index = pool->free_head;
    if ((size_t)index >= pool->capacity || pool->allocated[index] != 0u) return HYR_MEMORY_INVALID;
    memcpy(&next, pool->storage + (size_t)index * pool->stride, sizeof(next));
    pool->free_head = next;
    pool->allocated[index] = 1u;
    --pool->free_count;
    ++pool->live_count;
    if (pool->live_count > pool->high_water) pool->high_water = pool->live_count;
    *out_memory = pool->storage + (size_t)index * pool->stride;
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_pool_free(HyrPool *pool, void *memory)
{
    uintptr_t base;
    uintptr_t address;
    uintptr_t distance;
    size_t index;
    uint32_t old_head;
    if (pool == NULL || pool->initialized != 1u || memory == NULL) return HYR_MEMORY_INVALID;
    base = (uintptr_t)pool->storage;
    address = (uintptr_t)memory;
    if (address < base) return HYR_MEMORY_INVALID;
    distance = address - base;
    if (distance >= (uintptr_t)pool->storage_bytes || distance % (uintptr_t)pool->stride != 0u)
        return HYR_MEMORY_INVALID;
    index = (size_t)(distance / (uintptr_t)pool->stride);
    if (index >= pool->capacity) return HYR_MEMORY_INVALID;
    if (pool->allocated[index] == 0u) return HYR_MEMORY_DOUBLE_FREE;
    old_head = pool->free_head;
    memcpy(pool->storage + index * pool->stride, &old_head, sizeof(old_head));
    pool->allocated[index] = 0u;
    pool->free_head = (uint32_t)index;
    ++pool->free_count;
    --pool->live_count;
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_slab_init(HyrSlabAllocator *allocator, const HyrSlabClass *classes, size_t class_count)
{
    if (allocator == NULL || classes == NULL || class_count == 0u) return HYR_MEMORY_INVALID;
    for (size_t i = 0u; i < class_count; ++i) {
        if (classes[i].pool == NULL || classes[i].pool->initialized != 1u ||
            classes[i].payload_size == 0u || classes[i].payload_size > classes[i].pool->block_size ||
            (i != 0u && classes[i - 1u].payload_size >= classes[i].payload_size))
            return HYR_MEMORY_INVALID;
        for (size_t j = 0u; j < i; ++j) {
            const HyrPool *other = classes[j].pool;
            const uintptr_t base = (uintptr_t)classes[i].pool->storage;
            const uintptr_t end = base + (uintptr_t)classes[i].pool->storage_bytes;
            const uintptr_t other_base = (uintptr_t)other->storage;
            const uintptr_t other_end = other_base + (uintptr_t)other->storage_bytes;
            if (classes[i].pool == other ||
                (base < other_end && other_base < end)) return HYR_MEMORY_INVALID;
        }
    }
    *allocator = (HyrSlabAllocator){classes, class_count, 1u};
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_slab_alloc(HyrSlabAllocator *allocator, size_t bytes, size_t alignment, void **out_memory)
{
    if (allocator == NULL || allocator->initialized != 1u || bytes == 0u ||
        out_memory == NULL || !power_of_two(alignment)) return HYR_MEMORY_INVALID;
    for (size_t i = 0u; i < allocator->class_count; ++i) {
        HyrPool *pool = allocator->classes[i].pool;
        if (allocator->classes[i].payload_size >= bytes && pool->alignment >= alignment)
            return hyr_pool_alloc(pool, out_memory);
    }
    return HYR_MEMORY_CAPACITY;
}

HyrMemoryStatus hyr_slab_free(HyrSlabAllocator *allocator, void *memory)
{
    const uintptr_t address = (uintptr_t)memory;
    if (allocator == NULL || allocator->initialized != 1u || memory == NULL)
        return HYR_MEMORY_INVALID;
    for (size_t i = 0u; i < allocator->class_count; ++i) {
        HyrPool *pool = allocator->classes[i].pool;
        const uintptr_t base = (uintptr_t)pool->storage;
        if (address >= base && address - base < (uintptr_t)pool->storage_bytes)
            return hyr_pool_free(pool, memory);
    }
    return HYR_MEMORY_NOT_FOUND;
}

HyrMemoryStatus hyr_memory_tracker_init(
    HyrMemoryTracker *tracker, HyrMemoryRecord *records, size_t record_capacity)
{
    if (tracker == NULL || records == NULL || record_capacity == 0u ||
        record_capacity > SIZE_MAX / sizeof(*records)) return HYR_MEMORY_INVALID;
    memset(records, 0, record_capacity * sizeof(*records));
    *tracker = (HyrMemoryTracker){records, record_capacity, {0u, 0u, 0u, 0u, 0u}, 1u};
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_memory_track_alloc(
    HyrMemoryTracker *tracker, void *memory, size_t bytes, uint32_t tag,
    uint64_t tick, uint64_t callsite_hash)
{
    size_t free_slot = SIZE_MAX;
    if (tracker == NULL || tracker->initialized != 1u || memory == NULL || bytes == 0u)
        return HYR_MEMORY_INVALID;
    for (size_t i = 0u; i < tracker->capacity; ++i) {
        HyrMemoryRecord *record = &tracker->records[i];
        if (record->active != 0u && record->memory == memory) {
            ++tracker->stats.tracking_failures;
            return HYR_MEMORY_INVALID;
        }
        if (record->active == 0u && free_slot == SIZE_MAX) free_slot = i;
    }
    if (free_slot == SIZE_MAX) {
        ++tracker->stats.tracking_failures;
        return HYR_MEMORY_CAPACITY;
    }
    tracker->records[free_slot] = (HyrMemoryRecord){memory, bytes, tag, tick, callsite_hash, 1u};
    ++tracker->stats.active_allocations;
    ++tracker->stats.total_allocations;
    if (tracker->stats.active_allocations > tracker->stats.peak_allocations)
        tracker->stats.peak_allocations = tracker->stats.active_allocations;
    return HYR_MEMORY_OK;
}

HyrMemoryStatus hyr_memory_track_free(HyrMemoryTracker *tracker, void *memory)
{
    if (tracker == NULL || tracker->initialized != 1u || memory == NULL) return HYR_MEMORY_INVALID;
    for (size_t i = 0u; i < tracker->capacity; ++i) {
        HyrMemoryRecord *record = &tracker->records[i];
        if (record->active != 0u && record->memory == memory) {
            memset(record, 0, sizeof(*record));
            --tracker->stats.active_allocations;
            ++tracker->stats.total_frees;
            return HYR_MEMORY_OK;
        }
    }
    return HYR_MEMORY_NOT_FOUND;
}

HyrMemoryStatus hyr_memory_tracker_stats(const HyrMemoryTracker *tracker, HyrMemoryStats *out_stats)
{
    if (tracker == NULL || tracker->initialized != 1u || out_stats == NULL) return HYR_MEMORY_INVALID;
    *out_stats = tracker->stats;
    return HYR_MEMORY_OK;
}

size_t hyr_memory_tracker_leaks(const HyrMemoryTracker *tracker)
{
    return tracker != NULL && tracker->initialized == 1u ? tracker->stats.active_allocations : 0u;
}
