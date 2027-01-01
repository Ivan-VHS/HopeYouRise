#include "hyr/hyr_camera_rig.h"

#include <limits.h>
#include <string.h>

#define CAMERA_Q16_ONE INT64_C(65536)

static int rig_valid(const HyrCameraRig *rig) {
    return rig != NULL && rig->initialized == 1u;
}

static int32_t clamp_i64(int64_t value) {
    if (value < INT32_MIN) return INT32_MIN;
    if (value > INT32_MAX) return INT32_MAX;
    return (int32_t)value;
}

static int32_t clamp_range_i32(int32_t value, int32_t minimum, int32_t maximum) {
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static uint64_t camera_random(uint64_t *state) {
    uint64_t value = *state;
    value ^= value >> 12u;
    value ^= value << 25u;
    value ^= value >> 27u;
    *state = value;
    return value * UINT64_C(2685821657736338717);
}

static int32_t random_offset(uint64_t *state, int32_t amplitude) {
    const uint64_t span = (uint64_t)(uint32_t)amplitude * 2u + 1u;
    return (int32_t)((int64_t)(camera_random(state) % span) - amplitude);
}

HyrCameraStatus hyr_camera_rig_init(
    HyrCameraRig *rig, int32_t viewport_width_q16,
    int32_t viewport_height_q16, int32_t initial_zoom_q16) {
    if (rig == NULL || viewport_width_q16 <= 0 || viewport_height_q16 <= 0 ||
        initial_zoom_q16 <= 0) return HYR_CAMERA_INVALID;
    memset(rig, 0, sizeof(*rig));
    rig->viewport_width_q16 = viewport_width_q16;
    rig->viewport_height_q16 = viewport_height_q16;
    rig->zoom_q16 = initial_zoom_q16;
    rig->min_zoom_q16 = initial_zoom_q16 / 4;
    rig->max_zoom_q16 = initial_zoom_q16 > INT32_MAX / 4
        ? INT32_MAX : initial_zoom_q16 * 4;
    if (rig->min_zoom_q16 <= 0) rig->min_zoom_q16 = 1;
    rig->smoothing_q16 = 16384u;
    rig->initialized = 1u;
    return HYR_CAMERA_OK;
}

HyrCameraStatus hyr_camera_rig_set_limits(
    HyrCameraRig *rig, int32_t min_zoom_q16, int32_t max_zoom_q16,
    int32_t padding_q16) {
    if (!rig_valid(rig) || min_zoom_q16 <= 0 ||
        max_zoom_q16 < min_zoom_q16 || padding_q16 < 0) return HYR_CAMERA_INVALID;
    rig->min_zoom_q16 = min_zoom_q16;
    rig->max_zoom_q16 = max_zoom_q16;
    rig->padding_q16 = padding_q16;
    rig->zoom_q16 = clamp_range_i32(rig->zoom_q16, min_zoom_q16, max_zoom_q16);
    return HYR_CAMERA_OK;
}

HyrCameraStatus hyr_camera_rig_set_deadzone(
    HyrCameraRig *rig, int32_t half_width_q16, int32_t half_height_q16) {
    if (!rig_valid(rig) || half_width_q16 < 0 || half_height_q16 < 0) {
        return HYR_CAMERA_INVALID;
    }
    rig->deadzone_x_q16 = half_width_q16;
    rig->deadzone_y_q16 = half_height_q16;
    return HYR_CAMERA_OK;
}

HyrCameraStatus hyr_camera_rig_set_smoothing(HyrCameraRig *rig, uint32_t smoothing_q16) {
    if (!rig_valid(rig) || smoothing_q16 == 0u || smoothing_q16 > 65536u) {
        return HYR_CAMERA_INVALID;
    }
    rig->smoothing_q16 = smoothing_q16;
    return HYR_CAMERA_OK;
}

HyrCameraStatus hyr_camera_rig_set_bounds(HyrCameraRig *rig, HyrCameraBounds bounds) {
    if (!rig_valid(rig) || bounds.min_x_q16 >= bounds.max_x_q16 ||
        bounds.min_y_q16 >= bounds.max_y_q16) return HYR_CAMERA_INVALID;
    rig->bounds = bounds;
    rig->bounds_enabled = 1u;
    return HYR_CAMERA_OK;
}

HyrCameraStatus hyr_camera_rig_disable_bounds(HyrCameraRig *rig) {
    if (!rig_valid(rig)) return HYR_CAMERA_INVALID;
    rig->bounds_enabled = 0u;
    return HYR_CAMERA_OK;
}

HyrCameraStatus hyr_camera_rig_shake(
    HyrCameraRig *rig, int32_t amplitude_q16, uint32_t duration_ticks, uint64_t seed) {
    if (!rig_valid(rig) || amplitude_q16 < 0 || duration_ticks > 4096u ||
        (duration_ticks != 0u && amplitude_q16 == 0)) return HYR_CAMERA_INVALID;
    rig->shake_amplitude_q16 = amplitude_q16;
    rig->shake_total_ticks = duration_ticks;
    rig->shake_remaining_ticks = duration_ticks;
    rig->shake_state = seed == 0u ? UINT64_C(0x9e3779b97f4a7c15) : seed;
    rig->shake_x_q16 = 0;
    rig->shake_y_q16 = 0;
    return HYR_CAMERA_OK;
}

static int32_t smooth_toward(int32_t current, int32_t target, uint32_t factor) {
    const int64_t difference = (int64_t)target - current;
    return clamp_i64((int64_t)current + difference * factor / CAMERA_Q16_ONE);
}

static void clamp_camera_to_bounds(HyrCameraRig *rig) {
    if (rig->bounds_enabled == 0u) return;
    const int64_t half_width = (int64_t)rig->viewport_width_q16 * CAMERA_Q16_ONE /
        (2 * rig->zoom_q16);
    const int64_t half_height = (int64_t)rig->viewport_height_q16 * CAMERA_Q16_ONE /
        (2 * rig->zoom_q16);
    const int64_t min_x = (int64_t)rig->bounds.min_x_q16 + half_width;
    const int64_t max_x = (int64_t)rig->bounds.max_x_q16 - half_width;
    const int64_t min_y = (int64_t)rig->bounds.min_y_q16 + half_height;
    const int64_t max_y = (int64_t)rig->bounds.max_y_q16 - half_height;
    if (min_x > max_x) rig->x_q16 = (int32_t)(((int64_t)rig->bounds.min_x_q16 + rig->bounds.max_x_q16) / 2);
    else rig->x_q16 = clamp_i64(clamp_range_i32(rig->x_q16,
        clamp_i64(min_x), clamp_i64(max_x)));
    if (min_y > max_y) rig->y_q16 = (int32_t)(((int64_t)rig->bounds.min_y_q16 + rig->bounds.max_y_q16) / 2);
    else rig->y_q16 = clamp_i64(clamp_range_i32(rig->y_q16,
        clamp_i64(min_y), clamp_i64(max_y)));
}

static HyrCameraStatus update_shake(HyrCameraRig *rig, uint32_t ticks) {
    if (rig->shake_remaining_ticks == 0u) {
        rig->shake_x_q16 = 0;
        rig->shake_y_q16 = 0;
        return HYR_CAMERA_OK;
    }
    if (ticks > 4096u) return HYR_CAMERA_INVALID;
    for (uint32_t i = 0u; i < ticks && rig->shake_remaining_ticks != 0u; ++i) {
        const int64_t scaled = (int64_t)rig->shake_amplitude_q16 *
            rig->shake_remaining_ticks / rig->shake_total_ticks;
        const int32_t amplitude = clamp_i64(scaled);
        rig->shake_x_q16 = random_offset(&rig->shake_state, amplitude);
        rig->shake_y_q16 = random_offset(&rig->shake_state, amplitude);
        --rig->shake_remaining_ticks;
    }
    if (rig->shake_remaining_ticks == 0u) {
        rig->shake_x_q16 = 0;
        rig->shake_y_q16 = 0;
        rig->shake_amplitude_q16 = 0;
    }
    return HYR_CAMERA_OK;
}

HyrCameraStatus hyr_camera_rig_step(
    HyrCameraRig *rig, const HyrCameraTarget *targets, size_t target_count,
    uint32_t ticks, HyrCameraOutput *out_camera) {
    if (!rig_valid(rig) || out_camera == NULL ||
        (targets == NULL && target_count != 0u) ||
        target_count > HYR_CAMERA_MAX_TARGETS || ticks == 0u || ticks > 4096u) {
        return HYR_CAMERA_INVALID;
    }
    int32_t min_x = INT32_MAX, min_y = INT32_MAX;
    int32_t max_x = INT32_MIN, max_y = INT32_MIN;
    uint32_t active_count = 0u;
    for (size_t i = 0u; i < target_count; ++i) {
        if (targets[i].active == 0u) continue;
        if (targets[i].reserved[0] != 0u || targets[i].reserved[1] != 0u ||
            targets[i].reserved[2] != 0u) return HYR_CAMERA_INVALID;
        if (targets[i].x_q16 < min_x) min_x = targets[i].x_q16;
        if (targets[i].x_q16 > max_x) max_x = targets[i].x_q16;
        if (targets[i].y_q16 < min_y) min_y = targets[i].y_q16;
        if (targets[i].y_q16 > max_y) max_y = targets[i].y_q16;
        ++active_count;
    }
    if (active_count == 0u) {
        HyrCameraStatus shake_status = update_shake(rig, ticks);
        if (shake_status != HYR_CAMERA_OK) return shake_status;
        *out_camera = (HyrCameraOutput){
            rig->x_q16, rig->y_q16, rig->zoom_q16, rig->shake_x_q16, rig->shake_y_q16
        };
        return HYR_CAMERA_OK;
    }
    const int64_t center_x = ((int64_t)min_x + max_x) / 2;
    const int64_t center_y = ((int64_t)min_y + max_y) / 2;
    const int64_t span_x = ((int64_t)max_x - min_x) / 2 + rig->padding_q16;
    const int64_t span_y = ((int64_t)max_y - min_y) / 2 + rig->padding_q16;
    const int64_t fit_x = span_x <= 0 ? INT32_MAX :
        (int64_t)rig->viewport_width_q16 * CAMERA_Q16_ONE / (2 * span_x);
    const int64_t fit_y = span_y <= 0 ? INT32_MAX :
        (int64_t)rig->viewport_height_q16 * CAMERA_Q16_ONE / (2 * span_y);
    const int32_t target_zoom = clamp_range_i32(
        clamp_i64(fit_x < fit_y ? fit_x : fit_y), rig->min_zoom_q16, rig->max_zoom_q16);

    int64_t desired_x = rig->x_q16;
    int64_t desired_y = rig->y_q16;
    if (center_x < (int64_t)rig->x_q16 - rig->deadzone_x_q16 ||
        center_x > (int64_t)rig->x_q16 + rig->deadzone_x_q16) desired_x = center_x;
    if (center_y < (int64_t)rig->y_q16 - rig->deadzone_y_q16 ||
        center_y > (int64_t)rig->y_q16 + rig->deadzone_y_q16) desired_y = center_y;
    if (desired_x < INT32_MIN || desired_x > INT32_MAX ||
        desired_y < INT32_MIN || desired_y > INT32_MAX) return HYR_CAMERA_OVERFLOW;

    for (uint32_t step = 0u; step < ticks; ++step) {
        rig->x_q16 = smooth_toward(rig->x_q16, (int32_t)desired_x, rig->smoothing_q16);
        rig->y_q16 = smooth_toward(rig->y_q16, (int32_t)desired_y, rig->smoothing_q16);
        rig->zoom_q16 = smooth_toward(rig->zoom_q16, target_zoom, rig->smoothing_q16);
        clamp_camera_to_bounds(rig);
    }
    const HyrCameraStatus shake_status = update_shake(rig, ticks);
    if (shake_status != HYR_CAMERA_OK) return shake_status;
    *out_camera = (HyrCameraOutput){
        rig->x_q16, rig->y_q16, rig->zoom_q16, rig->shake_x_q16, rig->shake_y_q16
    };
    return HYR_CAMERA_OK;
}
