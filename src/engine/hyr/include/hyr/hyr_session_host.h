#ifndef HYR_SESSION_HOST_H
#define HYR_SESSION_HOST_H

#include <stdint.h>
#include "hyr/hyr.h"
#include "hyr/hyr_input.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_SESSION_HOST_ABI_MAJOR 1u
#define HYR_SESSION_HOST_ABI_MINOR 0u
#define HYR_SESSION_HOST_MAX_WIDTH 16384u
#define HYR_SESSION_HOST_MAX_HEIGHT 16384u
#define HYR_SESSION_HOST_MAX_INPUT_EVENTS 512u
#define HYR_SESSION_HOST_MAX_RENDER_COMMANDS 65536u
#define HYR_SESSION_HOST_MAX_SURFACE_BYTES UINT64_C(268435456)
#define HYR_SESSION_HOST_MAX_MEMORY_BYTES UINT64_C(4294967296)
#define HYR_SESSION_HOST_ARGB8888 1u

typedef enum HyrSessionHostState {
    HYR_SESSION_HOST_ACTIVE = 1u,
    HYR_SESSION_HOST_BACKGROUND = 2u,
    HYR_SESSION_HOST_SUSPENDED = 3u,
    HYR_SESSION_HOST_STOPPING = 4u,
    HYR_SESSION_HOST_REVOKED = 5u
} HyrSessionHostState;

enum {
    HYR_HOST_CAP_CLOCK_READ = UINT64_C(1) << 0,
    HYR_HOST_CAP_INPUT_READ = UINT64_C(1) << 1,
    HYR_HOST_CAP_SURFACE_PRESENT = UINT64_C(1) << 2
};
#define HYR_HOST_CAP_KNOWN_MASK UINT64_C(0x07)
#define HYR_HOST_CAP_ACTIVE_REQUIRED UINT64_C(0x07)

typedef enum HyrSessionHostStatus {
    HYR_SESSION_HOST_OK = 0,
    HYR_SESSION_HOST_INVALID_ARGUMENT = -1,
    HYR_SESSION_HOST_ABI_MISMATCH = -2,
    HYR_SESSION_HOST_STALE = -3,
    HYR_SESSION_HOST_ACCESS_DENIED = -4,
    HYR_SESSION_HOST_BAD_STATE = -5,
    HYR_SESSION_HOST_QUOTA_EXCEEDED = -6
} HyrSessionHostStatus;

typedef struct HyrSessionHostLease {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t state;
    uint32_t tick_rate_hz;
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t authority_epoch;
    uint64_t capabilities;
    uint64_t surface_id;
    uint64_t surface_generation;
    uint32_t surface_width;
    uint32_t surface_height;
    uint32_t surface_pitch_bytes;
    uint32_t pixel_format;
    uint64_t surface_buffer_bytes;
    uint64_t max_surface_bytes;
    uint64_t max_memory_bytes;
    uint32_t max_input_events_per_tick;
    uint32_t max_render_commands;
    uint32_t max_frame_time_us;
    uint32_t max_workers;
    uint64_t input_sequence_floor;
    uint64_t tick_id_floor;
} HyrSessionHostLease;

typedef int (*HyrSessionClockProvider)(
    void *context, const HyrSessionHostLease *lease, uint64_t *out_tick_id);
typedef int (*HyrSessionInputProvider)(
    void *context, const HyrSessionHostLease *lease,
    HyrInputEvent *events, uint32_t capacity, uint32_t *out_count);
typedef int (*HyrSessionPresentProvider)(
    void *context, const HyrSessionHostLease *lease,
    const HyrDrawCommand *commands, uint32_t command_count,
    const HyrTextureSlot *textures, uint32_t texture_count);

typedef struct HyrSessionHostApi {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t capabilities;
    void *context;
    HyrSessionClockProvider read_clock;
    HyrSessionInputProvider read_input;
    HyrSessionPresentProvider present;
} HyrSessionHostApi;

typedef struct HyrSessionHostGuard {
    HyrSessionHostLease lease;
    uint64_t last_input_sequence;
    uint64_t last_tick_id;
    uint32_t initialized;
    uint32_t reserved;
} HyrSessionHostGuard;

typedef struct HyrSessionPresentRequest {
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t authority_epoch;
    uint64_t surface_id;
    uint64_t surface_generation;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_bytes;
    uint32_t pixel_format;
    uint64_t buffer_bytes;
    uint32_t command_count;
    uint32_t frame_time_us;
} HyrSessionPresentRequest;

/* Validates a host callback table and the lease it claims to serve.
 * It does not authenticate the host; callers must obtain the table from a
 * trusted platform adapter. */
HyrSessionHostStatus hyr_session_host_api_validate(
    const HyrSessionHostApi *api, const HyrSessionHostLease *lease);
HyrSessionHostStatus hyr_session_host_guard_init(
    HyrSessionHostGuard *guard, const HyrSessionHostLease *lease);
HyrSessionHostStatus hyr_session_host_guard_refresh(
    HyrSessionHostGuard *guard, const HyrSessionHostLease *lease);
HyrSessionHostStatus hyr_session_host_admit_input(
    HyrSessionHostGuard *guard, uint64_t session_id,
    uint64_t session_generation, uint64_t authority_epoch,
    uint64_t sequence, uint64_t tick_id, uint32_t event_count);
HyrSessionHostStatus hyr_session_host_admit_present(
    const HyrSessionHostGuard *guard, const HyrSessionPresentRequest *request);
const char *hyr_session_host_status_name(HyrSessionHostStatus status);

#ifdef __cplusplus
}
#endif
#endif
