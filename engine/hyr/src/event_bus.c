#include "hyr/hyr_event_bus.h"

#include <string.h>

static int bus_valid(const HyrEventBus *bus) {
    return bus != NULL && bus->initialized == 1u &&
        bus->count <= HYR_EVENT_QUEUE_CAPACITY &&
        bus->next_sequence != 0u &&
        bus->has_published <= 1u &&
        bus->has_drained <= 1u &&
        bus->reserved == 0u &&
        (bus->has_published != 0u || bus->last_published_tick == 0u) &&
        (bus->has_drained != 0u || bus->last_drained_tick == 0u);
}

static int ranges_overlap(
    const void *left,
    size_t left_size,
    const void *right,
    size_t right_size) {
    uintptr_t left_begin;
    uintptr_t right_begin;

    if (left_size == 0u || right_size == 0u) return 0;
    if (left == NULL || right == NULL) return 1;

    left_begin = (uintptr_t)left;
    right_begin = (uintptr_t)right;
    if (left_size > UINTPTR_MAX - left_begin ||
        right_size > UINTPTR_MAX - right_begin) return 1;

    return left_begin < right_begin + right_size &&
        right_begin < left_begin + left_size;
}

HyrEventStatus hyr_event_bus_init(HyrEventBus *bus) {
    if (bus == NULL) return HYR_EVENT_INVALID;
    memset(bus, 0, sizeof(*bus));
    bus->next_sequence = 1u;
    bus->initialized = 1u;
    return HYR_EVENT_OK;
}

HyrEventStatus hyr_event_publish(HyrEventBus *bus, HyrEvent event) {
    if (!bus_valid(bus) || event.type_id == 0u || event.sequence != 0u ||
        event.payload_size > HYR_EVENT_PAYLOAD_BYTES ||
        (event.source_id == 0u) != (event.source_generation == 0u)) {
        return HYR_EVENT_INVALID;
    }
    if (event.flags != 0u) return HYR_EVENT_INVALID;
    if (bus->has_published != 0u && event.tick < bus->last_published_tick) {
        return HYR_EVENT_ORDER;
    }
    if (bus->has_drained != 0u && event.tick <= bus->last_drained_tick) {
        return HYR_EVENT_ORDER;
    }
    if (bus->count >= HYR_EVENT_QUEUE_CAPACITY ||
        bus->next_sequence == UINT64_MAX) return HYR_EVENT_CAPACITY;

    HyrEvent stored;
    memset(&stored, 0, sizeof(stored));
    stored.tick = event.tick;
    stored.sequence = bus->next_sequence++;
    stored.correlation_id = event.correlation_id;
    stored.type_id = event.type_id;
    stored.source_id = event.source_id;
    stored.source_generation = event.source_generation;
    stored.payload_size = event.payload_size;
    stored.flags = event.flags;
    if (stored.payload_size != 0u) {
        memcpy(stored.payload, event.payload, stored.payload_size);
    }
    bus->queue[bus->count++] = stored;
    bus->last_published_tick = stored.tick;
    bus->has_published = 1u;
    return HYR_EVENT_OK;
}

HyrEventStatus hyr_event_drain_through(
    HyrEventBus *bus, uint64_t tick, HyrEvent *events,
    size_t capacity, size_t *required_events) {
    size_t event_bytes;
    size_t count = 0u;

    if (!bus_valid(bus) || required_events == NULL ||
        (events == NULL && capacity != 0u) ||
        capacity > SIZE_MAX / sizeof(*events)) {
        return HYR_EVENT_INVALID;
    }

    event_bytes = capacity * sizeof(*events);
    if (ranges_overlap(bus, sizeof(*bus), required_events, sizeof(*required_events)) ||
        ranges_overlap(events, event_bytes, bus, sizeof(*bus)) ||
        ranges_overlap(events, event_bytes, required_events, sizeof(*required_events))) {
        return HYR_EVENT_INVALID;
    }

    if (bus->has_drained != 0u && tick <= bus->last_drained_tick) {
        return HYR_EVENT_ORDER;
    }

    while (count < bus->count && bus->queue[count].tick <= tick) ++count;
    *required_events = count;
    if (count > capacity || (count != 0u && events == NULL)) {
        return HYR_EVENT_BUFFER_SMALL;
    }

    if (count != 0u) {
        memcpy(events, bus->queue, count * sizeof(bus->queue[0]));
        memmove(bus->queue, bus->queue + count,
            (size_t)(bus->count - count) * sizeof(bus->queue[0]));
        memset(bus->queue + (bus->count - count), 0,
            count * sizeof(bus->queue[0]));
        bus->count -= (uint32_t)count;
    }

    bus->last_drained_tick = tick;
    bus->has_drained = 1u;
    return HYR_EVENT_OK;
}

HyrEventStatus hyr_event_peek(
    const HyrEventBus *bus, size_t index, HyrEvent *out_event) {
    if (!bus_valid(bus) || out_event == NULL ||
        ranges_overlap(bus, sizeof(*bus), out_event, sizeof(*out_event))) {
        return HYR_EVENT_INVALID;
    }
    if (index >= bus->count) return HYR_EVENT_BUFFER_SMALL;
    *out_event = bus->queue[index];
    return HYR_EVENT_OK;
}

uint32_t hyr_event_pending_count(const HyrEventBus *bus) {
    return bus_valid(bus) ? bus->count : 0u;
}

void hyr_event_bus_clear(HyrEventBus *bus) {
    if (!bus_valid(bus)) return;
    memset(bus->queue, 0, sizeof(bus->queue));
    bus->count = 0u;
}
