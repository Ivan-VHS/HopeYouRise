#ifndef HYR_MEMORY_H
#define HYR_MEMORY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum HyrMemoryStatus {
    HYR_MEMORY_OK = 0,
    HYR_MEMORY_INVALID,
    HYR_MEMORY_CAPACITY,
    HYR_MEMORY_ALIGNMENT,
    HYR_MEMORY_NOT_FOUND,
    HYR_MEMORY_DOUBLE_FREE
} HyrMemoryStatus;

typedef struct HyrLinearArena {
    uint8_t *memory;
    size_t capacity;
    size_t offset;
    size_t high_water;
    uint64_t generation;
    uint8_t initialized;
} HyrLinearArena;

HyrMemoryStatus hyr_linear_init(HyrLinearArena *arena, void *storage, size_t bytes);
HyrMemoryStatus hyr_linear_alloc(HyrLinearArena *arena, size_t bytes, size_t alignment, void **out_memory);
HyrMemoryStatus hyr_linear_reset(HyrLinearArena *arena);
size_t hyr_linear_remaining(const HyrLinearArena *arena);

typedef struct HyrPool {
    uint8_t *storage;
    uint8_t *allocated;
    size_t storage_bytes;
    size_t block_size;
    size_t stride;
    size_t alignment;
    size_t capacity;
    size_t free_count;
    size_t live_count;
    size_t high_water;
    uint32_t free_head;
    uint8_t initialized;
} HyrPool;

HyrMemoryStatus hyr_pool_init(HyrPool *pool, void *storage, size_t storage_bytes, size_t block_size, size_t alignment, uint8_t *allocated_state, size_t state_bytes);
HyrMemoryStatus hyr_pool_alloc(HyrPool *pool, void **out_memory);
HyrMemoryStatus hyr_pool_free(HyrPool *pool, void *memory);

typedef struct HyrSlabClass {
    size_t payload_size;
    HyrPool *pool;
} HyrSlabClass;

typedef struct HyrSlabAllocator {
    const HyrSlabClass *classes;
    size_t class_count;
    uint8_t initialized;
} HyrSlabAllocator;

HyrMemoryStatus hyr_slab_init(HyrSlabAllocator *allocator, const HyrSlabClass *classes, size_t class_count);
HyrMemoryStatus hyr_slab_alloc(HyrSlabAllocator *allocator, size_t bytes, size_t alignment, void **out_memory);
HyrMemoryStatus hyr_slab_free(HyrSlabAllocator *allocator, void *memory);

typedef struct HyrMemoryRecord {
    void *memory;
    size_t bytes;
    uint32_t tag;
    uint64_t tick;
    uint64_t callsite_hash;
    uint8_t active;
} HyrMemoryRecord;

typedef struct HyrMemoryStats {
    size_t active_allocations;
    size_t peak_allocations;
    uint64_t total_allocations;
    uint64_t total_frees;
    uint64_t tracking_failures;
} HyrMemoryStats;

typedef struct HyrMemoryTracker {
    HyrMemoryRecord *records;
    size_t capacity;
    HyrMemoryStats stats;
    uint8_t initialized;
} HyrMemoryTracker;

HyrMemoryStatus hyr_memory_tracker_init(HyrMemoryTracker *tracker, HyrMemoryRecord *records, size_t record_capacity);
HyrMemoryStatus hyr_memory_track_alloc(HyrMemoryTracker *tracker, void *memory, size_t bytes, uint32_t tag, uint64_t tick, uint64_t callsite_hash);
HyrMemoryStatus hyr_memory_track_free(HyrMemoryTracker *tracker, void *memory);
HyrMemoryStatus hyr_memory_tracker_stats(const HyrMemoryTracker *tracker, HyrMemoryStats *out_stats);
size_t hyr_memory_tracker_leaks(const HyrMemoryTracker *tracker);

#ifdef __cplusplus
}
#endif
#endif
