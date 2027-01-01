#ifndef HYR_INPUT_H
#define HYR_INPUT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_INPUT_MAX_DEVICES 8u
#define HYR_INPUT_QUEUE_CAPACITY 512u
#define HYR_INPUT_MAX_BINDINGS 64u
#define HYR_INPUT_HISTORY_CAPACITY 32u
#define HYR_INPUT_MAX_ACTIONS 32u

typedef enum HyrInputStatus {
    HYR_INPUT_OK = 0,
    HYR_INPUT_INVALID,
    HYR_INPUT_CAPACITY,
    HYR_INPUT_STALE,
    HYR_INPUT_ORDER,
    HYR_INPUT_EMPTY
} HyrInputStatus;

typedef enum HyrInputEventKind {
    HYR_INPUT_EVENT_BUTTON = 1,
    HYR_INPUT_EVENT_AXIS = 2,
    HYR_INPUT_EVENT_FOCUS_LOST = 3,
    HYR_INPUT_EVENT_FOCUS_GAINED = 4
} HyrInputEventKind;

typedef enum HyrInputBindingKind {
    HYR_INPUT_BIND_BUTTON = 1,
    HYR_INPUT_BIND_AXIS_POSITIVE = 2,
    HYR_INPUT_BIND_AXIS_NEGATIVE = 3
} HyrInputBindingKind;

typedef enum HyrSocdPolicy {
    HYR_SOCD_NEUTRAL = 0,
    HYR_SOCD_LAST_INPUT = 1,
    HYR_SOCD_UP_PRIORITY = 2
} HyrSocdPolicy;

typedef enum HyrMotionKind {
    HYR_MOTION_QCF = 1,
    HYR_MOTION_QCB = 2,
    HYR_MOTION_DP = 3,
    HYR_MOTION_CHARGE_FORWARD = 4,
    HYR_MOTION_CHARGE_BACK = 5
} HyrMotionKind;

enum {
    HYR_DIR_DOWN = 1u,
    HYR_DIR_FORWARD = 2u,
    HYR_DIR_DOWN_FORWARD = 3u,
    HYR_DIR_BACK = 4u,
    HYR_DIR_DOWN_BACK = 5u,
    HYR_DIR_UP = 8u,
    HYR_DIR_UP_FORWARD = 10u,
    HYR_DIR_UP_BACK = 12u
};

typedef struct HyrInputEvent {
    uint64_t tick;
    uint64_t sequence;
    uint32_t device_index;
    uint32_t device_generation;
    uint32_t control;
    int32_t value;
    uint8_t kind;
    uint8_t reserved[3];
} HyrInputEvent;

typedef struct HyrInputBinding {
    uint32_t device_index;
    uint32_t control;
    uint8_t action_bit;
    uint8_t kind;
    uint16_t threshold;
} HyrInputBinding;

typedef struct HyrInputDevice {
    uint64_t last_sequence;
    uint64_t last_tick;
    uint32_t generation;
    uint32_t buttons;
    int16_t axes[2];
    uint8_t active;
    uint8_t focused;
    uint8_t reserved[2];
} HyrInputDevice;

typedef struct HyrInputFrame {
    uint64_t tick;
    uint64_t sequence;
    uint32_t buttons;
    uint32_t pressed;
    uint32_t released;
    int16_t axis_x;
    int16_t axis_y;
    uint8_t directions;
    uint8_t reserved[7];
} HyrInputFrame;

typedef struct HyrInputHistoryEntry {
    uint64_t tick;
    uint8_t directions;
    uint8_t reserved[7];
} HyrInputHistoryEntry;

/* All storage is embedded and bounded. No allocator or platform API is used. */
typedef struct HyrInputSystem {
    HyrInputDevice devices[HYR_INPUT_MAX_DEVICES];
    HyrInputBinding bindings[HYR_INPUT_MAX_BINDINGS];
    HyrInputEvent queue[HYR_INPUT_QUEUE_CAPACITY];
    HyrInputHistoryEntry history[HYR_INPUT_HISTORY_CAPACITY];
    HyrInputFrame current;
    uint64_t next_frame_sequence;
    uint32_t binding_count;
    uint32_t queue_count;
    uint32_t history_count;
    uint32_t history_next;
    uint64_t last_consumed_tick;
    uint8_t socd_policy;
    uint8_t last_horizontal;
    uint8_t last_vertical;
    uint8_t initialized;
} HyrInputSystem;

HyrInputStatus hyr_input_init(HyrInputSystem *input, HyrSocdPolicy socd_policy);
HyrInputStatus hyr_input_device_connect(
    HyrInputSystem *input, uint32_t device_index, uint32_t generation);
HyrInputStatus hyr_input_device_disconnect(
    HyrInputSystem *input, uint32_t device_index, uint32_t generation);
HyrInputStatus hyr_input_bind(
    HyrInputSystem *input, HyrInputBinding binding);
HyrInputStatus hyr_input_unbind_action(
    HyrInputSystem *input, uint8_t action_bit);
HyrInputStatus hyr_input_submit(
    HyrInputSystem *input, HyrInputEvent event);
HyrInputStatus hyr_input_consume_tick(
    HyrInputSystem *input, uint64_t tick, HyrInputFrame *out_frame);
HyrInputStatus hyr_input_current(
    const HyrInputSystem *input, HyrInputFrame *out_frame);
int hyr_input_motion_matches(
    const HyrInputSystem *input, HyrMotionKind motion, int facing_right,
    uint32_t max_gap_ticks, uint32_t charge_ticks);

#ifdef __cplusplus
}
#endif
#endif
