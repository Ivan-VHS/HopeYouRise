#include "hyr/hyr_memory.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_linear(void)
{
    union { max_align_t alignment; uint8_t bytes[128]; } storage;
    HyrLinearArena arena;
    void *first = NULL;
    void *second = NULL;
    size_t before;
    uint64_t generation;
    assert(hyr_linear_init(&arena, storage.bytes, sizeof(storage.bytes)) == HYR_MEMORY_OK);
    assert(hyr_linear_alloc(&arena, 7u, 8u, &first) == HYR_MEMORY_OK);
    assert(((uintptr_t)first & 7u) == 0u);
    before = arena.offset;
    assert(hyr_linear_alloc(&arena, 1000u, 16u, &second) == HYR_MEMORY_CAPACITY);
    assert(arena.offset == before);
    generation = arena.generation;
    assert(hyr_linear_reset(&arena) == HYR_MEMORY_OK);
    assert(arena.offset == 0u && arena.generation != generation);
    assert(hyr_linear_alloc(&arena, 16u, 16u, &second) == HYR_MEMORY_OK);
    assert(((uintptr_t)second & 15u) == 0u);
}

static void test_pool_and_slab(void)
{
    union { max_align_t alignment; uint8_t bytes[256]; } small_storage;
    union { max_align_t alignment; uint8_t bytes[512]; } large_storage;
    uint8_t small_state[16];
    uint8_t large_state[16];
    HyrPool small_pool;
    HyrPool large_pool;
    HyrSlabClass classes[2];
    HyrSlabAllocator slab;
    void *a = NULL;
    void *b = NULL;
    assert(hyr_pool_init(&small_pool, small_storage.bytes, sizeof(small_storage.bytes),
        16u, 8u, small_state, sizeof(small_state)) == HYR_MEMORY_OK);
    assert(hyr_pool_init(&large_pool, large_storage.bytes, sizeof(large_storage.bytes),
        32u, 16u, large_state, sizeof(large_state)) == HYR_MEMORY_OK);
    classes[0] = (HyrSlabClass){16u, &small_pool};
    classes[1] = (HyrSlabClass){32u, &large_pool};
    assert(hyr_slab_init(&slab, classes, 2u) == HYR_MEMORY_OK);
    assert(hyr_slab_alloc(&slab, 12u, 8u, &a) == HYR_MEMORY_OK);
    assert(hyr_slab_alloc(&slab, 24u, 16u, &b) == HYR_MEMORY_OK);
    assert(small_pool.live_count == 1u && large_pool.live_count == 1u);
    assert(hyr_slab_free(&slab, a) == HYR_MEMORY_OK);
    assert(hyr_slab_free(&slab, a) == HYR_MEMORY_DOUBLE_FREE);
    assert(hyr_slab_free(&slab, b) == HYR_MEMORY_OK);
    assert(small_pool.live_count == 0u && large_pool.live_count == 0u);
    assert(hyr_slab_alloc(&slab, 64u, 8u, &a) == HYR_MEMORY_CAPACITY);
}

static void test_tracker(void)
{
    HyrMemoryRecord records[3];
    HyrMemoryTracker tracker;
    HyrMemoryStats stats;
    int a = 0;
    int b = 0;
    assert(hyr_memory_tracker_init(&tracker, records, 3u) == HYR_MEMORY_OK);
    assert(hyr_memory_track_alloc(&tracker, &a, sizeof(a), 7u, 10u, 101u) == HYR_MEMORY_OK);
    assert(hyr_memory_track_alloc(&tracker, &b, sizeof(b), 8u, 11u, 102u) == HYR_MEMORY_OK);
    assert(hyr_memory_track_alloc(&tracker, &a, sizeof(a), 7u, 12u, 103u) == HYR_MEMORY_INVALID);
    assert(hyr_memory_tracker_leaks(&tracker) == 2u);
    assert(hyr_memory_track_free(&tracker, &a) == HYR_MEMORY_OK);
    assert(hyr_memory_track_free(&tracker, &a) == HYR_MEMORY_NOT_FOUND);
    assert(hyr_memory_tracker_stats(&tracker, &stats) == HYR_MEMORY_OK);
    assert(stats.active_allocations == 1u && stats.peak_allocations == 2u);
    assert(stats.total_allocations == 2u && stats.total_frees == 1u);
}

int main(void)
{
    test_linear();
    test_pool_and_slab();
    test_tracker();
    puts("HYR memory tests: PASS");
    return 0;
}
