#include "hyr/hyr_motion.h"

#include <limits.h>
#include <string.h>

static int motion_track_binding_equal(const HyrMotionTrack *a, const HyrMotionTrack *b)
{
    return a->target_id == b->target_id && a->property_id == b->property_id;
}

HyrMotionStatus hyr_motion_clip_validate(const HyrMotionClip *clip)
{
    uint32_t i;

    if (clip == NULL || clip->schema_version != HYR_MOTION_CLIP_VERSION ||
        (clip->track_count != 0u && clip->tracks == NULL) ||
        (clip->key_count != 0u && clip->keys == NULL)) {
        return HYR_MOTION_INVALID;
    }
    if (clip->track_count > HYR_MOTION_MAX_TRACKS || clip->key_count > HYR_MOTION_MAX_KEYS) {
        return HYR_MOTION_CAPACITY;
    }

    for (i = 0u; i < clip->track_count; ++i) {
        const HyrMotionTrack *track = &clip->tracks[i];
        uint32_t j;
        uint32_t end;

        if (track->track_id == 0u || track->target_id == 0u || track->property_id == 0u ||
            track->key_count == 0u || track->component_count == 0u ||
            track->component_count > HYR_MOTION_VALUE_COMPONENTS ||
            track->first_key > clip->key_count ||
            track->key_count > clip->key_count - track->first_key) {
            return HYR_MOTION_INVALID;
        }

        end = track->first_key + track->key_count;
        for (j = track->first_key; j < end; ++j) {
            const HyrMotionKey *key = &clip->keys[j];
            if (key->time_ticks > clip->duration_ticks ||
                key->interpolation > (uint8_t)HYR_MOTION_SMOOTHSTEP) {
                return HYR_MOTION_INVALID;
            }
            if (j > track->first_key && clip->keys[j - 1u].time_ticks >= key->time_ticks) {
                return HYR_MOTION_INVALID;
            }
        }

        for (j = 0u; j < i; ++j) {
            if (clip->tracks[j].track_id == track->track_id ||
                motion_track_binding_equal(&clip->tracks[j], track)) {
                return HYR_MOTION_INVALID;
            }
        }
    }

    return HYR_MOTION_OK;
}

static uint64_t motion_abs_delta(int32_t a, int32_t b, int *negative)
{
    const int64_t delta = (int64_t)b - (int64_t)a;
    *negative = delta < 0;
    return (uint64_t)(delta < 0 ? -delta : delta);
}

static int32_t motion_apply_offset(int32_t start, uint64_t offset, int negative)
{
    const int64_t signed_offset = negative ? -(int64_t)offset : (int64_t)offset;
    const int64_t result = (int64_t)start + signed_offset;
    if (result > INT32_MAX) return INT32_MAX;
    if (result < INT32_MIN) return INT32_MIN;
    return (int32_t)result;
}

static int32_t motion_lerp_q16(int32_t start, int32_t end, uint32_t elapsed, uint32_t span)
{
    int negative;
    const uint64_t magnitude = motion_abs_delta(start, end, &negative);
    const uint64_t product = magnitude * (uint64_t)elapsed;
    const uint64_t offset = product / (uint64_t)span;
    return motion_apply_offset(start, offset, negative);
}

static uint32_t motion_mul_q16(uint32_t a, uint32_t b)
{
    return (uint32_t)(((uint64_t)a * (uint64_t)b + 32768u) / 65536u);
}

static int32_t motion_smoothstep_q16(int32_t start, int32_t end, uint32_t elapsed, uint32_t span)
{
    int negative;
    const uint64_t magnitude = motion_abs_delta(start, end, &negative);
    const uint32_t t = (uint32_t)(((uint64_t)elapsed * 65536u + (uint64_t)span / 2u) / (uint64_t)span);
    const uint32_t t2 = motion_mul_q16(t, t);
    const uint32_t two_t = t * 2u;
    const uint32_t three_minus_two_t = 196608u - two_t;
    const uint32_t smooth = motion_mul_q16(t2, three_minus_two_t);
    const uint64_t offset = (magnitude * (uint64_t)smooth + 32768u) / 65536u;
    return motion_apply_offset(start, offset, negative);
}

static const HyrMotionKey *motion_track_key_at(
    const HyrMotionClip *clip,
    const HyrMotionTrack *track,
    uint32_t time_ticks,
    const HyrMotionKey **out_right)
{
    uint32_t low = 0u;
    uint32_t high = track->key_count;

    *out_right = NULL;
    while (low < high) {
        const uint32_t middle = low + (high - low) / 2u;
        const HyrMotionKey *key = &clip->keys[track->first_key + middle];
        if (key->time_ticks <= time_ticks) low = middle + 1u;
        else high = middle;
    }

    if (low == 0u) return &clip->keys[track->first_key];
    if (low >= track->key_count) return &clip->keys[track->first_key + track->key_count - 1u];

    *out_right = &clip->keys[track->first_key + low];
    return &clip->keys[track->first_key + low - 1u];
}

static void motion_evaluate_track(
    const HyrMotionClip *clip,
    const HyrMotionTrack *track,
    uint32_t time_ticks,
    HyrMotionSample *sample)
{
    const HyrMotionKey *right;
    const HyrMotionKey *left = motion_track_key_at(clip, track, time_ticks, &right);
    uint32_t i;

    memset(sample, 0, sizeof(*sample));
    sample->track_id = track->track_id;
    sample->target_id = track->target_id;
    sample->property_id = track->property_id;
    sample->component_count = track->component_count;

    if (right == NULL || left->interpolation == (uint8_t)HYR_MOTION_STEP) {
        for (i = 0u; i < track->component_count; ++i) sample->value[i] = left->value[i];
        return;
    }

    {
        const uint32_t elapsed = time_ticks - left->time_ticks;
        const uint32_t span = right->time_ticks - left->time_ticks;
        for (i = 0u; i < track->component_count; ++i) {
            if (left->interpolation == (uint8_t)HYR_MOTION_SMOOTHSTEP) {
                sample->value[i] = motion_smoothstep_q16(left->value[i], right->value[i], elapsed, span);
            } else {
                sample->value[i] = motion_lerp_q16(left->value[i], right->value[i], elapsed, span);
            }
        }
    }
}

HyrMotionStatus hyr_motion_evaluate_validated(
    const HyrMotionClip *clip,
    uint32_t time_ticks,
    HyrMotionSample *samples,
    size_t sample_capacity,
    size_t *out_sample_count)
{
    uint32_t i;

    if (out_sample_count == NULL) return HYR_MOTION_INVALID;
    *out_sample_count = 0u;
    if (clip == NULL || clip->schema_version != HYR_MOTION_CLIP_VERSION ||
        clip->track_count > HYR_MOTION_MAX_TRACKS || clip->key_count > HYR_MOTION_MAX_KEYS ||
        (clip->track_count != 0u && clip->tracks == NULL) ||
        (clip->key_count != 0u && clip->keys == NULL)) return HYR_MOTION_INVALID;
    *out_sample_count = clip->track_count;
    if (sample_capacity < clip->track_count ||
        (clip->track_count != 0u && samples == NULL)) return HYR_MOTION_BUFFER_SMALL;

    for (i = 0u; i < clip->track_count; ++i) {
        motion_evaluate_track(clip, &clip->tracks[i], time_ticks, &samples[i]);
    }

    return HYR_MOTION_OK;
}

HyrMotionStatus hyr_motion_evaluate(
    const HyrMotionClip *clip,
    uint32_t time_ticks,
    HyrMotionSample *samples,
    size_t sample_capacity,
    size_t *out_sample_count)
{
    const HyrMotionStatus status = hyr_motion_clip_validate(clip);
    if (status != HYR_MOTION_OK) {
        if (out_sample_count != NULL) *out_sample_count = 0u;
        return status;
    }
    return hyr_motion_evaluate_validated(clip, time_ticks, samples, sample_capacity, out_sample_count);
}
