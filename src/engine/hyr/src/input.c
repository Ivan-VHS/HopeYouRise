#include "hyr/hyr_input.h"

#include <limits.h>
#include <string.h>

static int input_valid(const HyrInputSystem *input) {
    return input != NULL && input->initialized == 1u;
}

static int event_less(const HyrInputEvent *left, const HyrInputEvent *right) {
    if (left->tick != right->tick) return left->tick < right->tick;
    if (left->device_index != right->device_index) return left->device_index < right->device_index;
    return left->sequence < right->sequence;
}

HyrInputStatus hyr_input_init(HyrInputSystem *input, HyrSocdPolicy socd_policy) {
    if (input == NULL || socd_policy > HYR_SOCD_UP_PRIORITY) return HYR_INPUT_INVALID;
    memset(input, 0, sizeof(*input));
    input->socd_policy = (uint8_t)socd_policy;
    input->next_frame_sequence = 1u;
    input->initialized = 1u;
    return HYR_INPUT_OK;
}

HyrInputStatus hyr_input_device_connect(
    HyrInputSystem *input, uint32_t device_index, uint32_t generation) {
    if (!input_valid(input) || device_index >= HYR_INPUT_MAX_DEVICES || generation == 0u) {
        return HYR_INPUT_INVALID;
    }
    HyrInputDevice *device = &input->devices[device_index];
    if ((device->active == 1u && device->generation != generation) ||
        (device->active == 0u && device->generation != 0u && device->generation != generation)) {
        return HYR_INPUT_STALE;
    }
    *device = (HyrInputDevice){0};
    device->generation = generation;
    device->active = 1u;
    device->focused = 1u;
    return HYR_INPUT_OK;
}

HyrInputStatus hyr_input_device_disconnect(
    HyrInputSystem *input, uint32_t device_index, uint32_t generation) {
    if (!input_valid(input) || device_index >= HYR_INPUT_MAX_DEVICES || generation == 0u) {
        return HYR_INPUT_INVALID;
    }
    HyrInputDevice *device = &input->devices[device_index];
    if (device->active != 1u || device->generation != generation) return HYR_INPUT_STALE;
    device->buttons = 0u;
    device->axes[0] = 0;
    device->axes[1] = 0;
    device->active = 0u;
    device->focused = 0u;
    device->generation = generation == UINT32_MAX ? 1u : generation + 1u;
    return HYR_INPUT_OK;
}

HyrInputStatus hyr_input_bind(HyrInputSystem *input, HyrInputBinding binding) {
    if (!input_valid(input) || binding.device_index >= HYR_INPUT_MAX_DEVICES ||
        binding.action_bit >= HYR_INPUT_MAX_ACTIONS ||
        binding.kind < HYR_INPUT_BIND_BUTTON || binding.kind > HYR_INPUT_BIND_AXIS_NEGATIVE) {
        return HYR_INPUT_INVALID;
    }
    if (binding.kind == HYR_INPUT_BIND_BUTTON && binding.control >= 32u) return HYR_INPUT_INVALID;
    if (binding.kind != HYR_INPUT_BIND_BUTTON && binding.control >= 2u) return HYR_INPUT_INVALID;
    for (uint32_t i = 0u; i < input->binding_count; ++i) {
        HyrInputBinding *existing = &input->bindings[i];
        if (existing->device_index == binding.device_index &&
            existing->control == binding.control && existing->kind == binding.kind &&
            existing->action_bit == binding.action_bit) {
            existing->threshold = binding.threshold;
            return HYR_INPUT_OK;
        }
    }
    if (input->binding_count >= HYR_INPUT_MAX_BINDINGS) return HYR_INPUT_CAPACITY;
    input->bindings[input->binding_count] = binding;
    ++input->binding_count;
    return HYR_INPUT_OK;
}

HyrInputStatus hyr_input_unbind_action(HyrInputSystem *input, uint8_t action_bit) {
    if (!input_valid(input) || action_bit >= HYR_INPUT_MAX_ACTIONS) return HYR_INPUT_INVALID;
    uint32_t write = 0u;
    for (uint32_t read = 0u; read < input->binding_count; ++read) {
        if (input->bindings[read].action_bit != action_bit) {
            input->bindings[write++] = input->bindings[read];
        }
    }
    input->binding_count = write;
    return HYR_INPUT_OK;
}

HyrInputStatus hyr_input_submit(HyrInputSystem *input, HyrInputEvent event) {
    if (!input_valid(input) || event.device_index >= HYR_INPUT_MAX_DEVICES ||
        event.sequence == 0u || event.kind < HYR_INPUT_EVENT_BUTTON ||
        event.kind > HYR_INPUT_EVENT_FOCUS_GAINED) return HYR_INPUT_INVALID;
    if (event.reserved[0] != 0u || event.reserved[1] != 0u || event.reserved[2] != 0u) {
        return HYR_INPUT_INVALID;
    }
    HyrInputDevice *device = &input->devices[event.device_index];
    if (device->active != 1u || device->generation != event.device_generation) {
        return HYR_INPUT_STALE;
    }
    if (event.sequence <= device->last_sequence || event.tick < device->last_tick ||
        (input->next_frame_sequence > 1u && event.tick <= input->last_consumed_tick)) {
        return HYR_INPUT_ORDER;
    }
    if (event.kind == HYR_INPUT_EVENT_BUTTON && event.control >= 32u) return HYR_INPUT_INVALID;
    if (event.kind == HYR_INPUT_EVENT_AXIS &&
        (event.control >= 2u || event.value < INT16_MIN || event.value > INT16_MAX)) {
        return HYR_INPUT_INVALID;
    }
    if (input->queue_count >= HYR_INPUT_QUEUE_CAPACITY) return HYR_INPUT_CAPACITY;
    uint32_t position = input->queue_count;
    while (position > 0u && event_less(&event, &input->queue[position - 1u])) {
        input->queue[position] = input->queue[position - 1u];
        --position;
    }
    input->queue[position] = event;
    ++input->queue_count;
    device->last_sequence = event.sequence;
    device->last_tick = event.tick;
    return HYR_INPUT_OK;
}

static void apply_event(HyrInputDevice *device, const HyrInputEvent *event) {
    switch ((HyrInputEventKind)event->kind) {
        case HYR_INPUT_EVENT_BUTTON: {
            const uint32_t mask = UINT32_C(1) << event->control;
            if (event->value != 0) device->buttons |= mask;
            else device->buttons &= ~mask;
            break;
        }
        case HYR_INPUT_EVENT_AXIS:
            device->axes[event->control] = (int16_t)event->value;
            break;
        case HYR_INPUT_EVENT_FOCUS_LOST:
            device->focused = 0u;
            device->buttons = 0u;
            device->axes[0] = 0;
            device->axes[1] = 0;
            break;
        case HYR_INPUT_EVENT_FOCUS_GAINED:
            device->focused = 1u;
            device->buttons = 0u;
            device->axes[0] = 0;
            device->axes[1] = 0;
            break;
        default:
            break;
    }
}

static uint32_t build_actions(const HyrInputSystem *input) {
    uint32_t buttons = 0u;
    for (uint32_t i = 0u; i < input->binding_count; ++i) {
        const HyrInputBinding *binding = &input->bindings[i];
        const HyrInputDevice *device = &input->devices[binding->device_index];
        if (device->active != 1u || device->focused != 1u) continue;
        int active = 0;
        if (binding->kind == HYR_INPUT_BIND_BUTTON) {
            active = (device->buttons & (UINT32_C(1) << binding->control)) != 0u;
        } else {
            const int32_t axis = device->axes[binding->control];
            const int32_t threshold = binding->threshold == 0u ? 16384 : (int32_t)binding->threshold;
            active = binding->kind == HYR_INPUT_BIND_AXIS_POSITIVE
                ? axis >= threshold : axis <= -threshold;
        }
        if (active != 0) buttons |= UINT32_C(1) << binding->action_bit;
    }
    return buttons;
}

static void merge_axes(const HyrInputSystem *input, int16_t *axis_x, int16_t *axis_y) {
    int32_t chosen_x = 0;
    int32_t chosen_y = 0;
    uint32_t chosen_x_device = UINT32_MAX;
    uint32_t chosen_y_device = UINT32_MAX;
    for (uint32_t i = 0u; i < HYR_INPUT_MAX_DEVICES; ++i) {
        const HyrInputDevice *device = &input->devices[i];
        if (device->active != 1u || device->focused != 1u) continue;
        const int32_t x = device->axes[0];
        const int32_t y = device->axes[1];
        const int32_t abs_x = x < 0 ? -x : x;
        const int32_t abs_y = y < 0 ? -y : y;
        const int32_t chosen_abs_x = chosen_x < 0 ? -chosen_x : chosen_x;
        const int32_t chosen_abs_y = chosen_y < 0 ? -chosen_y : chosen_y;
        if (abs_x > chosen_abs_x || (abs_x == chosen_abs_x && i < chosen_x_device)) {
            chosen_x = x;
            chosen_x_device = i;
        }
        if (abs_y > chosen_abs_y || (abs_y == chosen_abs_y && i < chosen_y_device)) {
            chosen_y = y;
            chosen_y_device = i;
        }
    }
    *axis_x = (int16_t)chosen_x;
    *axis_y = (int16_t)chosen_y;
}

static uint8_t direction_from_state(
    HyrInputSystem *input, uint32_t actions, int16_t axis_x, int16_t axis_y) {
    const int left = (actions & (UINT32_C(1) << 0u)) != 0u || axis_x < -16384;
    const int right = (actions & (UINT32_C(1) << 1u)) != 0u || axis_x > 16384;
    const int down = (actions & (UINT32_C(1) << 2u)) != 0u || axis_y < -16384;
    const int up = (actions & (UINT32_C(1) << 3u)) != 0u || axis_y > 16384;
    int horizontal = right - left;
    int vertical = up - down;
    if (horizontal == 0 && left != 0 && right != 0) {
        if (input->socd_policy == HYR_SOCD_LAST_INPUT) {
            horizontal = input->last_horizontal == 1u ? 1 :
                (input->last_horizontal == 2u ? -1 : 0);
        } else horizontal = 0;
    }
    if (vertical == 0 && up != 0 && down != 0) {
        if (input->socd_policy == HYR_SOCD_LAST_INPUT) {
            vertical = input->last_vertical == 1u ? 1 :
                (input->last_vertical == 2u ? -1 : 0);
        } else if (input->socd_policy == HYR_SOCD_UP_PRIORITY) vertical = 1;
        else vertical = 0;
    }
    if (horizontal != 0) input->last_horizontal = (uint8_t)(horizontal > 0 ? 1u : 2u);
    if (vertical != 0) input->last_vertical = (uint8_t)(vertical > 0 ? 1u : 2u);
    if (vertical < 0) {
        if (horizontal > 0) return HYR_DIR_DOWN_FORWARD;
        if (horizontal < 0) return HYR_DIR_DOWN_BACK;
        return HYR_DIR_DOWN;
    }
    if (vertical > 0) {
        if (horizontal > 0) return HYR_DIR_UP_FORWARD;
        if (horizontal < 0) return HYR_DIR_UP_BACK;
        return HYR_DIR_UP;
    }
    if (horizontal > 0) return HYR_DIR_FORWARD;
    if (horizontal < 0) return HYR_DIR_BACK;
    return 0u;
}

HyrInputStatus hyr_input_consume_tick(
    HyrInputSystem *input, uint64_t tick, HyrInputFrame *out_frame) {
    if (!input_valid(input) || out_frame == NULL) return HYR_INPUT_INVALID;
    if (input->next_frame_sequence == UINT64_MAX) return HYR_INPUT_CAPACITY;
    if (input->next_frame_sequence > 1u && tick <= input->last_consumed_tick) {
        return HYR_INPUT_ORDER;
    }
    while (input->queue_count != 0u && input->queue[0].tick <= tick) {
        HyrInputEvent event = input->queue[0];
        memmove(&input->queue[0], &input->queue[1],
            (size_t)(input->queue_count - 1u) * sizeof(input->queue[0]));
        --input->queue_count;
        HyrInputDevice *device = &input->devices[event.device_index];
        if (device->active == 1u && device->generation == event.device_generation) {
            apply_event(device, &event);
        }
    }
    const uint32_t buttons = build_actions(input);
    const uint32_t newly_pressed = buttons & ~input->current.buttons;
    const uint32_t left_bit = UINT32_C(1) << 0u;
    const uint32_t right_bit = UINT32_C(1) << 1u;
    const uint32_t down_bit = UINT32_C(1) << 2u;
    const uint32_t up_bit = UINT32_C(1) << 3u;
    if ((newly_pressed & left_bit) != 0u && (newly_pressed & right_bit) == 0u) input->last_horizontal = 2u;
    else if ((newly_pressed & right_bit) != 0u && (newly_pressed & left_bit) == 0u) input->last_horizontal = 1u;
    if ((newly_pressed & down_bit) != 0u && (newly_pressed & up_bit) == 0u) input->last_vertical = 2u;
    else if ((newly_pressed & up_bit) != 0u && (newly_pressed & down_bit) == 0u) input->last_vertical = 1u;
    int16_t axis_x = 0;
    int16_t axis_y = 0;
    merge_axes(input, &axis_x, &axis_y);
    HyrInputFrame frame = {0};
    frame.tick = tick;
    frame.sequence = input->next_frame_sequence++;
    frame.buttons = buttons;
    frame.pressed = buttons & ~input->current.buttons;
    frame.released = input->current.buttons & ~buttons;
    frame.axis_x = axis_x;
    frame.axis_y = axis_y;
    frame.directions = direction_from_state(input, buttons, axis_x, axis_y);
    input->current = frame;
    input->last_consumed_tick = tick;
    input->history[input->history_next] = (HyrInputHistoryEntry){tick, frame.directions, {0}};
    input->history_next = (input->history_next + 1u) % HYR_INPUT_HISTORY_CAPACITY;
    if (input->history_count < HYR_INPUT_HISTORY_CAPACITY) ++input->history_count;
    *out_frame = frame;
    return HYR_INPUT_OK;
}

HyrInputStatus hyr_input_current(const HyrInputSystem *input, HyrInputFrame *out_frame) {
    if (!input_valid(input) || out_frame == NULL) return HYR_INPUT_INVALID;
    *out_frame = input->current;
    return HYR_INPUT_OK;
}

static uint8_t relative_direction(uint8_t direction, int facing_right) {
    if (facing_right != 0) return direction;
    switch (direction) {
        case HYR_DIR_FORWARD: return HYR_DIR_BACK;
        case HYR_DIR_BACK: return HYR_DIR_FORWARD;
        case HYR_DIR_DOWN_FORWARD: return HYR_DIR_DOWN_BACK;
        case HYR_DIR_DOWN_BACK: return HYR_DIR_DOWN_FORWARD;
        case HYR_DIR_UP_FORWARD: return HYR_DIR_UP_BACK;
        case HYR_DIR_UP_BACK: return HYR_DIR_UP_FORWARD;
        default: return direction;
    }
}

static int collect_motion_samples(
    const HyrInputSystem *input, int facing_right, uint32_t max_gap,
    uint8_t *directions, uint64_t *ticks, size_t capacity, size_t *out_count) {
    *out_count = 0u;
    if (input->history_count == 0u) return 0;
    for (uint32_t offset = 0u; offset < input->history_count; ++offset) {
        const uint32_t index = (input->history_next + HYR_INPUT_HISTORY_CAPACITY -
            1u - offset) % HYR_INPUT_HISTORY_CAPACITY;
        const HyrInputHistoryEntry *entry = &input->history[index];
        const uint8_t direction = relative_direction(entry->directions, facing_right);
        if (direction == 0u) continue;
        if (*out_count != 0u && directions[*out_count - 1u] == direction) continue;
        if (*out_count >= capacity) return 0;
        directions[*out_count] = direction;
        ticks[*out_count] = entry->tick;
        ++*out_count;
        if (*out_count > 1u && max_gap != 0u &&
            ticks[*out_count - 2u] - ticks[*out_count - 1u] > max_gap) break;
    }
    return 1;
}

static int charge_motion_matches(
    const HyrInputSystem *input, HyrMotionKind motion, int facing_right,
    uint32_t max_gap_ticks, uint32_t charge_ticks) {
    if (input->history_count < 2u) return 0;
    const uint32_t latest_index = (input->history_next +
        HYR_INPUT_HISTORY_CAPACITY - 1u) % HYR_INPUT_HISTORY_CAPACITY;
    const HyrInputHistoryEntry *latest = &input->history[latest_index];
    const uint8_t release_direction = motion == HYR_MOTION_CHARGE_BACK
        ? HYR_DIR_BACK : HYR_DIR_FORWARD;
    const uint8_t charge_direction = motion == HYR_MOTION_CHARGE_BACK
        ? HYR_DIR_FORWARD : HYR_DIR_BACK;
    if (relative_direction(latest->directions, facing_right) != release_direction) return 0;
    uint64_t newest_charge_tick = 0u;
    uint64_t oldest_charge_tick = 0u;
    int found_charge = 0;
    for (uint32_t offset = 1u; offset < input->history_count; ++offset) {
        const uint32_t index = (input->history_next +
            HYR_INPUT_HISTORY_CAPACITY - 1u - offset) % HYR_INPUT_HISTORY_CAPACITY;
        const HyrInputHistoryEntry *entry = &input->history[index];
        const uint8_t direction = relative_direction(entry->directions, facing_right);
        if (direction == 0u || direction == release_direction) continue;
        if (direction == charge_direction) {
            if (found_charge == 0) {
                newest_charge_tick = entry->tick;
                oldest_charge_tick = entry->tick;
                found_charge = 1;
            } else {
                oldest_charge_tick = entry->tick;
            }
            continue;
        }
        if (found_charge != 0) break;
        return 0;
    }
    if (found_charge == 0 || latest->tick < newest_charge_tick ||
        latest->tick < oldest_charge_tick) return 0;
    if (max_gap_ticks != 0u && latest->tick - newest_charge_tick > max_gap_ticks) return 0;
    return latest->tick - oldest_charge_tick >= charge_ticks;
}

int hyr_input_motion_matches(
    const HyrInputSystem *input, HyrMotionKind motion, int facing_right,
    uint32_t max_gap_ticks, uint32_t charge_ticks) {
    if (!input_valid(input) || motion < HYR_MOTION_QCF ||
        motion > HYR_MOTION_CHARGE_BACK) return 0;
    if (motion == HYR_MOTION_CHARGE_FORWARD || motion == HYR_MOTION_CHARGE_BACK) {
        return charge_motion_matches(input, motion, facing_right, max_gap_ticks, charge_ticks);
    }
    uint8_t directions[HYR_INPUT_HISTORY_CAPACITY];
    uint64_t ticks[HYR_INPUT_HISTORY_CAPACITY];
    size_t count = 0u;
    if (!collect_motion_samples(input, facing_right, max_gap_ticks,
        directions, ticks, HYR_INPUT_HISTORY_CAPACITY, &count)) return 0;
    if (motion == HYR_MOTION_QCF || motion == HYR_MOTION_QCB || motion == HYR_MOTION_DP) {
        const uint8_t *pattern = NULL;
        static const uint8_t qcf[3] = {HYR_DIR_DOWN, HYR_DIR_DOWN_FORWARD, HYR_DIR_FORWARD};
        static const uint8_t qcb[3] = {HYR_DIR_DOWN, HYR_DIR_DOWN_BACK, HYR_DIR_BACK};
        static const uint8_t dp[3] = {HYR_DIR_FORWARD, HYR_DIR_DOWN, HYR_DIR_DOWN_FORWARD};
        pattern = motion == HYR_MOTION_QCF ? qcf : (motion == HYR_MOTION_QCB ? qcb : dp);
        if (count < 3u) return 0;
        return directions[2] == pattern[0] && directions[1] == pattern[1] && directions[0] == pattern[2];
    }
    if (count < 2u) return 0;
    const uint8_t charge_dir = motion == HYR_MOTION_CHARGE_BACK ? HYR_DIR_FORWARD : HYR_DIR_BACK;
    const uint8_t release_dir = motion == HYR_MOTION_CHARGE_BACK ? HYR_DIR_BACK : HYR_DIR_FORWARD;
    if (directions[0] != release_dir || directions[1] != charge_dir) return 0;
    const uint64_t held = ticks[0] - ticks[1];
    return held >= charge_ticks;
}
