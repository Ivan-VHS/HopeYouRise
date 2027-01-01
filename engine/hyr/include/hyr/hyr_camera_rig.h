#ifndef HYR_CAMERA_RIG_H
#define HYR_CAMERA_RIG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_CAMERA_MAX_TARGETS 8u

typedef enum HyrCameraStatus {
    HYR_CAMERA_OK = 0,
    HYR_CAMERA_INVALID,
    HYR_CAMERA_OVERFLOW
} HyrCameraStatus;

typedef struct HyrCameraTarget {
    uint32_t stable_id;
    int32_t x_q16;
    int32_t y_q16;
    uint8_t active;
    uint8_t reserved[3];
} HyrCameraTarget;

typedef struct HyrCameraBounds {
    int32_t min_x_q16;
    int32_t min_y_q16;
    int32_t max_x_q16;
    int32_t max_y_q16;
} HyrCameraBounds;

typedef struct HyrCameraOutput {
    int32_t x_q16;
    int32_t y_q16;
    int32_t zoom_q16;
    int32_t shake_x_q16;
    int32_t shake_y_q16;
} HyrCameraOutput;

typedef struct HyrCameraRig {
    int32_t x_q16;
    int32_t y_q16;
    int32_t zoom_q16;
    int32_t viewport_width_q16;
    int32_t viewport_height_q16;
    int32_t padding_q16;
    int32_t deadzone_x_q16;
    int32_t deadzone_y_q16;
    int32_t min_zoom_q16;
    int32_t max_zoom_q16;
    uint32_t smoothing_q16;
    HyrCameraBounds bounds;
    uint64_t shake_state;
    uint32_t shake_total_ticks;
    uint32_t shake_remaining_ticks;
    int32_t shake_amplitude_q16;
    int32_t shake_x_q16;
    int32_t shake_y_q16;
    uint8_t bounds_enabled;
    uint8_t initialized;
    uint8_t reserved[2];
} HyrCameraRig;

HyrCameraStatus hyr_camera_rig_init(
    HyrCameraRig *rig, int32_t viewport_width_q16,
    int32_t viewport_height_q16, int32_t initial_zoom_q16);
HyrCameraStatus hyr_camera_rig_set_limits(
    HyrCameraRig *rig, int32_t min_zoom_q16, int32_t max_zoom_q16,
    int32_t padding_q16);
HyrCameraStatus hyr_camera_rig_set_deadzone(
    HyrCameraRig *rig, int32_t half_width_q16, int32_t half_height_q16);
HyrCameraStatus hyr_camera_rig_set_smoothing(HyrCameraRig *rig, uint32_t smoothing_q16);
HyrCameraStatus hyr_camera_rig_set_bounds(HyrCameraRig *rig, HyrCameraBounds bounds);
HyrCameraStatus hyr_camera_rig_disable_bounds(HyrCameraRig *rig);
HyrCameraStatus hyr_camera_rig_shake(
    HyrCameraRig *rig, int32_t amplitude_q16, uint32_t duration_ticks, uint64_t seed);
HyrCameraStatus hyr_camera_rig_step(
    HyrCameraRig *rig, const HyrCameraTarget *targets, size_t target_count,
    uint32_t ticks, HyrCameraOutput *out_camera);

#ifdef __cplusplus
}
#endif
#endif
