#ifndef HYR_EVENT_BUS_H
#define HYR_EVENT_BUS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_EVENT_QUEUE_CAPACITY 256u
#define HYR_EVENT_PAYLOAD_BYTES 32u

typedef enum HyrEventStatus {
    HYR_EVENT_OK = 0,
    HYR_EVENT_INVALID,
    HYR_EVENT_CAPACITY,
    HYR_EVENT_ORDER,
    HYR_EVENT_BUFFER_SMALL
} HyrEventStatus;

typedef struct HyrEvent {
    uint64_t tick;
    uint64_t sequence;
    uint64_t correlation_id;
    uint32_t type_id;
    uint32_t source_id;
    uint32_t source_generation;
    uint16_t payload_size;
    uint16_t flags;
    uint8_t payload[HYR_EVENT_PAYLOAD_BYTES];
} HyrEvent;

typedef struct HyrEventBus {
    HyrEvent queue[HYR_EVENT_QUEUE_CAPACITY];
    uint64_t next_sequence;
    uint64_t last_published_tick;
    uint64_t last_drained_tick;
    uint32_t count;
    uint8_t initialized;
    uint8_t has_published;
    uint8_t has_drained;
    uint8_t reserved;
} HyrEventBus;

HyrEventStatus hyr_event_bus_init(HyrEventBus *bus);
HyrEventStatus hyr_event_publish(HyrEventBus *bus, HyrEvent event);
/* Output buffers must not overlap the bus or each other. A short buffer is
 * all-or-nothing: no queued event is consumed. */
HyrEventStatus hyr_event_drain_through(
    HyrEventBus *bus, uint64_t tick, HyrEvent *events,
    size_t capacity, size_t *required_events);
HyrEventStatus hyr_event_peek(
    const HyrEventBus *bus, size_t index, HyrEvent *out_event);
uint32_t hyr_event_pending_count(const HyrEventBus *bus);

/* Discard pending records without resetting sequence or tick watermarks.
 * Reinitialize the bus to begin a new independent event timeline. */
void hyr_event_bus_clear(HyrEventBus *bus);

#ifdef __cplusplus
}
#endif
#endif
