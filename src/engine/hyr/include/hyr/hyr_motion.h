#ifndef HYR_MOTION_H
#define HYR_MOTION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_MOTION_CLIP_VERSION 1u
#define HYR_MOTION_MAX_TRACKS 4096u
#define HYR_MOTION_MAX_KEYS 65536u
#define HYR_MOTION_VALUE_COMPONENTS 4u

typedef enum HyrMotionStatus {
    HYR_MOTION_OK = 0,
    HYR_MOTION_INVALID,
    HYR_MOTION_BUFFER_SMALL,
    HYR_MOTION_CAPACITY
} HyrMotionStatus;

typedef enum HyrMotionInterpolation {
    HYR_MOTION_STEP = 0,
    HYR_MOTION_LINEAR = 1,
    HYR_MOTION_SMOOTHSTEP = 2
} HyrMotionInterpolation;

typedef struct HyrMotionKey {
    uint32_t time_ticks;
    int32_t value[HYR_MOTION_VALUE_COMPONENTS]; /* Signed Q16.16 values. */
    uint8_t interpolation; /* Curve used from this key to the next key. */
    uint8_t reserved[3];
} HyrMotionKey;

typedef struct HyrMotionTrack {
    uint64_t track_id;
    uint64_t target_id;
    uint64_t property_id;
    uint32_t first_key;
    uint32_t key_count;
    uint8_t component_count;
    uint8_t reserved[3];
} HyrMotionTrack;

typedef struct HyrMotionClip {
    uint32_t schema_version;
    uint32_t duration_ticks;
    const HyrMotionTrack *tracks;
    uint32_t track_count;
    const HyrMotionKey *keys;
    uint32_t key_count;
} HyrMotionClip;

typedef struct HyrMotionSample {
    uint64_t track_id;
    uint64_t target_id;
    uint64_t property_id;
    int32_t value[HYR_MOTION_VALUE_COMPONENTS];
    uint8_t component_count;
    uint8_t reserved[3];
} HyrMotionSample;

/* Clips are immutable views over caller-owned arrays. Values use Q16.16.
 * Tracks in one clip may not write the same target/property pair. */
HyrMotionStatus hyr_motion_clip_validate(const HyrMotionClip *clip);

/* Fast path for a clip already accepted by hyr_motion_clip_validate(). The
 * caller must keep the clip and both backing arrays immutable until evaluation
 * is finished. Time outside the clip clamps to the first/last key. Output is
 * atomic: on failure no sample is written. */
HyrMotionStatus hyr_motion_evaluate_validated(
    const HyrMotionClip *clip,
    uint32_t time_ticks,
    HyrMotionSample *samples,
    size_t sample_capacity,
    size_t *out_sample_count);

/* Validates and evaluates a clip in one call. Prefer evaluate_validated() in
 * a hot loop after validating an immutable clip once. Time outside the clip
 * clamps to the first/last key; output is atomic on failure. */
HyrMotionStatus hyr_motion_evaluate(
    const HyrMotionClip *clip,
    uint32_t time_ticks,
    HyrMotionSample *samples,
    size_t sample_capacity,
    size_t *out_sample_count);

#ifdef __cplusplus
}
#endif

#endif
