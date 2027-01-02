#include "hyr/hyr_motion.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define Q16(v) ((int32_t)((v) * 65536))

static void test_linear_scalar_and_vector(void)
{
    const HyrMotionTrack tracks[] = {
        {1u, 100u, 1u, 0u, 2u, 1u, {0u, 0u, 0u}},
        {2u, 100u, 2u, 2u, 2u, 2u, {0u, 0u, 0u}}
    };
    const HyrMotionKey keys[] = {
        {0u, {Q16(0), 0, 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}},
        {10u, {Q16(10), 0, 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}},
        {0u, {Q16(2), Q16(4), 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}},
        {10u, {Q16(6), Q16(8), 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}}
    };
    const HyrMotionClip clip = {HYR_MOTION_CLIP_VERSION, 10u, tracks, 2u, keys, 4u};
    HyrMotionSample samples[2];
    size_t count = 0u;

    assert(hyr_motion_clip_validate(&clip) == HYR_MOTION_OK);
    assert(hyr_motion_evaluate_validated(&clip, 5u, samples, 2u, &count) == HYR_MOTION_OK);
    assert(count == 2u);
    assert(samples[0].value[0] == Q16(5));
    assert(samples[1].value[0] == Q16(4));
    assert(samples[1].value[1] == Q16(6));
    assert(samples[1].component_count == 2u);
}

static void test_step_and_clamping(void)
{
    const HyrMotionTrack track = {3u, 101u, 7u, 0u, 2u, 1u, {0u, 0u, 0u}};
    const HyrMotionKey keys[] = {
        {3u, {Q16(1), 0, 0, 0}, HYR_MOTION_STEP, {0u, 0u, 0u}},
        {8u, {Q16(9), 0, 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}}
    };
    const HyrMotionClip clip = {HYR_MOTION_CLIP_VERSION, 12u, &track, 1u, keys, 2u};
    HyrMotionSample sample;
    size_t count = 0u;

    assert(hyr_motion_evaluate(&clip, 0u, &sample, 1u, &count) == HYR_MOTION_OK);
    assert(sample.value[0] == Q16(1));
    assert(hyr_motion_evaluate(&clip, 7u, &sample, 1u, &count) == HYR_MOTION_OK);
    assert(sample.value[0] == Q16(1));
    assert(hyr_motion_evaluate(&clip, 8u, &sample, 1u, &count) == HYR_MOTION_OK);
    assert(sample.value[0] == Q16(9));
    assert(hyr_motion_evaluate(&clip, UINT32_MAX, &sample, 1u, &count) == HYR_MOTION_OK);
    assert(sample.value[0] == Q16(9));
}

static void test_smoothstep_and_extreme_values(void)
{
    const HyrMotionTrack tracks[] = {
        {4u, 102u, 9u, 0u, 2u, 1u, {0u, 0u, 0u}},
        {5u, 103u, 10u, 2u, 2u, 1u, {0u, 0u, 0u}}
    };
    const HyrMotionKey keys[] = {
        {0u, {0, 0, 0, 0}, HYR_MOTION_SMOOTHSTEP, {0u, 0u, 0u}},
        {100u, {Q16(10), 0, 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}},
        {0u, {INT32_MIN, 0, 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}},
        {UINT32_MAX, {INT32_MAX, 0, 0, 0}, HYR_MOTION_LINEAR, {0u, 0u, 0u}}
    };
    const HyrMotionClip clip = {HYR_MOTION_CLIP_VERSION, UINT32_MAX, tracks, 2u, keys, 4u};
    HyrMotionSample samples[2];
    size_t count = 0u;

    assert(hyr_motion_evaluate(&clip, 50u, samples, 2u, &count) == HYR_MOTION_OK);
    assert(samples[0].value[0] == Q16(5));
    assert(samples[1].value[0] > INT32_MIN && samples[1].value[0] < INT32_MAX);
    assert(hyr_motion_evaluate(&clip, UINT32_MAX, samples, 2u, &count) == HYR_MOTION_OK);
    assert(samples[1].value[0] == INT32_MAX);
}

static void test_atomic_capacity_and_validation(void)
{
    const HyrMotionTrack tracks[] = {
        {6u, 104u, 11u, 0u, 1u, 1u, {0u, 0u, 0u}},
        {7u, 105u, 12u, 1u, 1u, 1u, {0u, 0u, 0u}}
    };
    const HyrMotionKey keys[] = {
        {0u, {Q16(1), 0, 0, 0}, HYR_MOTION_STEP, {0u, 0u, 0u}},
        {0u, {Q16(2), 0, 0, 0}, HYR_MOTION_STEP, {0u, 0u, 0u}}
    };
    const HyrMotionClip clip = {HYR_MOTION_CLIP_VERSION, 1u, tracks, 2u, keys, 2u};
    HyrMotionSample samples[2];
    HyrMotionSample before[2];
    size_t count = 0u;

    memset(samples, 0x5A, sizeof(samples));
    memcpy(before, samples, sizeof(samples));
    assert(hyr_motion_evaluate(&clip, 0u, samples, 1u, &count) == HYR_MOTION_BUFFER_SMALL);
    assert(count == 2u);
    assert(memcmp(samples, before, sizeof(samples)) == 0);

    {
        HyrMotionTrack invalid = tracks[0];
        HyrMotionKey bad_keys[] = {keys[0], keys[0]};
        invalid.key_count = 2u;
        HyrMotionClip bad = {HYR_MOTION_CLIP_VERSION, 1u, &invalid, 1u, bad_keys, 2u};
        assert(hyr_motion_clip_validate(&bad) == HYR_MOTION_INVALID);
    }
    {
        HyrMotionTrack duplicates[] = {tracks[0], tracks[0]};
        HyrMotionClip bad = {HYR_MOTION_CLIP_VERSION, 1u, duplicates, 2u, keys, 2u};
        assert(hyr_motion_clip_validate(&bad) == HYR_MOTION_INVALID);
    }
    {
        HyrMotionClip wrong_version = clip;
        wrong_version.schema_version = 99u;
        assert(hyr_motion_clip_validate(&wrong_version) == HYR_MOTION_INVALID);
    }
    {
        HyrMotionClip too_many = clip;
        too_many.track_count = HYR_MOTION_MAX_TRACKS + 1u;
        assert(hyr_motion_clip_validate(&too_many) == HYR_MOTION_CAPACITY);
    }
}

static void test_deterministic_repeat(void)
{
    const HyrMotionTrack track = {8u, 106u, 13u, 0u, 2u, 4u, {0u, 0u, 0u}};
    const HyrMotionKey keys[] = {
        {0u, {INT32_MIN, -1, 0, INT32_MAX}, HYR_MOTION_SMOOTHSTEP, {0u, 0u, 0u}},
        {UINT32_MAX, {INT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN}, HYR_MOTION_LINEAR, {0u, 0u, 0u}}
    };
    const HyrMotionClip clip = {HYR_MOTION_CLIP_VERSION, UINT32_MAX, &track, 1u, keys, 2u};
    HyrMotionSample a;
    HyrMotionSample b;
    size_t count_a = 0u;
    size_t count_b = 0u;

    assert(hyr_motion_evaluate(&clip, 123456789u, &a, 1u, &count_a) == HYR_MOTION_OK);
    assert(hyr_motion_evaluate(&clip, 123456789u, &b, 1u, &count_b) == HYR_MOTION_OK);
    assert(count_a == count_b);
    assert(memcmp(&a, &b, sizeof(a)) == 0);
}

int main(void)
{
    test_linear_scalar_and_vector();
    test_step_and_clamping();
    test_smoothstep_and_extreme_values();
    test_atomic_capacity_and_validation();
    test_deterministic_repeat();
    puts("HYR motion track tests passed");
    return 0;
}
