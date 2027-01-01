#include "hyr/hyr_session_host.h"

#include <string.h>

static int multiply_u64(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL || (b != 0u && a > UINT64_MAX / b)) return 0;
    *out = a * b;
    return 1;
}

static HyrSessionHostStatus validate_lease(const HyrSessionHostLease *lease)
{
    uint64_t minimum_pitch, minimum_buffer;
    if (lease == NULL) return HYR_SESSION_HOST_INVALID_ARGUMENT;
    if (lease->struct_size != (uint32_t)sizeof(*lease) ||
        lease->abi_major != HYR_SESSION_HOST_ABI_MAJOR ||
        lease->abi_minor > HYR_SESSION_HOST_ABI_MINOR)
        return HYR_SESSION_HOST_ABI_MISMATCH;
    if (lease->state < HYR_SESSION_HOST_ACTIVE ||
        lease->state > HYR_SESSION_HOST_REVOKED ||
        lease->tick_rate_hz == 0u || lease->tick_rate_hz > 240u ||
        lease->session_id == 0u || lease->session_generation == 0u ||
        lease->authority_epoch == 0u)
        return HYR_SESSION_HOST_INVALID_ARGUMENT;
    if ((lease->capabilities & ~HYR_HOST_CAP_KNOWN_MASK) != 0u)
        return HYR_SESSION_HOST_ACCESS_DENIED;
    if (lease->state == HYR_SESSION_HOST_ACTIVE &&
        (lease->capabilities & HYR_HOST_CAP_ACTIVE_REQUIRED) != HYR_HOST_CAP_ACTIVE_REQUIRED)
        return HYR_SESSION_HOST_ACCESS_DENIED;
    if (lease->state != HYR_SESSION_HOST_REVOKED &&
        (lease->capabilities & HYR_HOST_CAP_CLOCK_READ) == 0u)
        return HYR_SESSION_HOST_ACCESS_DENIED;
    if (lease->surface_id == 0u || lease->surface_generation == 0u ||
        lease->surface_width == 0u || lease->surface_width > HYR_SESSION_HOST_MAX_WIDTH ||
        lease->surface_height == 0u || lease->surface_height > HYR_SESSION_HOST_MAX_HEIGHT ||
        lease->pixel_format != HYR_SESSION_HOST_ARGB8888)
        return HYR_SESSION_HOST_INVALID_ARGUMENT;
    if (!multiply_u64(lease->surface_width, UINT64_C(4), &minimum_pitch) ||
        lease->surface_pitch_bytes < minimum_pitch ||
        !multiply_u64(lease->surface_pitch_bytes, lease->surface_height, &minimum_buffer) ||
        lease->surface_buffer_bytes < minimum_buffer)
        return HYR_SESSION_HOST_INVALID_ARGUMENT;
    if (lease->max_surface_bytes < lease->surface_buffer_bytes ||
        lease->max_surface_bytes > HYR_SESSION_HOST_MAX_SURFACE_BYTES ||
        lease->max_memory_bytes == 0u ||
        lease->max_memory_bytes > HYR_SESSION_HOST_MAX_MEMORY_BYTES ||
        lease->max_input_events_per_tick == 0u ||
        lease->max_input_events_per_tick > HYR_SESSION_HOST_MAX_INPUT_EVENTS ||
        lease->max_render_commands == 0u ||
        lease->max_render_commands > HYR_SESSION_HOST_MAX_RENDER_COMMANDS ||
        lease->max_frame_time_us == 0u || lease->max_frame_time_us > 100000u ||
        lease->max_workers == 0u || lease->max_workers > 32u)
        return HYR_SESSION_HOST_QUOTA_EXCEEDED;
    return HYR_SESSION_HOST_OK;
}

static HyrSessionHostStatus validate_guard(const HyrSessionHostGuard *guard)
{
    if (guard == NULL || guard->initialized != 1u || guard->reserved != 0u)
        return HYR_SESSION_HOST_INVALID_ARGUMENT;
    return validate_lease(&guard->lease);
}

static int authority_matches(const HyrSessionHostLease *lease,
    uint64_t id, uint64_t generation, uint64_t epoch)
{
    return lease->session_id == id &&
        lease->session_generation == generation &&
        lease->authority_epoch == epoch;
}


static int session_transition_allowed(uint32_t old_state, uint32_t new_state)
{
    if (old_state == new_state) return 1;
    switch (old_state) {
        case HYR_SESSION_HOST_ACTIVE:
        case HYR_SESSION_HOST_BACKGROUND:
        case HYR_SESSION_HOST_SUSPENDED:
            return new_state == HYR_SESSION_HOST_ACTIVE ||
                new_state == HYR_SESSION_HOST_BACKGROUND ||
                new_state == HYR_SESSION_HOST_SUSPENDED ||
                new_state == HYR_SESSION_HOST_STOPPING ||
                new_state == HYR_SESSION_HOST_REVOKED;
        case HYR_SESSION_HOST_STOPPING:
            return new_state == HYR_SESSION_HOST_REVOKED;
        case HYR_SESSION_HOST_REVOKED:
        default:
            return 0;
    }
}

static int surface_descriptor_changed(
    const HyrSessionHostLease *old_lease,
    const HyrSessionHostLease *new_lease
)
{
    return old_lease->surface_id != new_lease->surface_id ||
        old_lease->surface_width != new_lease->surface_width ||
        old_lease->surface_height != new_lease->surface_height ||
        old_lease->surface_pitch_bytes != new_lease->surface_pitch_bytes ||
        old_lease->pixel_format != new_lease->pixel_format ||
        old_lease->surface_buffer_bytes != new_lease->surface_buffer_bytes;
}

HyrSessionHostStatus hyr_session_host_api_validate(
    const HyrSessionHostApi *api, const HyrSessionHostLease *lease)
{
    HyrSessionHostStatus status = validate_lease(lease);
    if (status != HYR_SESSION_HOST_OK) return status;
    if (api == NULL) return HYR_SESSION_HOST_INVALID_ARGUMENT;
    if (api->struct_size != (uint32_t)sizeof(*api) ||
        api->abi_major != HYR_SESSION_HOST_ABI_MAJOR ||
        api->abi_minor > HYR_SESSION_HOST_ABI_MINOR)
        return HYR_SESSION_HOST_ABI_MISMATCH;
    if ((api->capabilities & ~HYR_HOST_CAP_KNOWN_MASK) != 0u ||
        api->capabilities != lease->capabilities)
        return HYR_SESSION_HOST_ACCESS_DENIED;
    if (((api->capabilities & HYR_HOST_CAP_CLOCK_READ) != 0u && api->read_clock == NULL) ||
        ((api->capabilities & HYR_HOST_CAP_INPUT_READ) != 0u && api->read_input == NULL) ||
        ((api->capabilities & HYR_HOST_CAP_SURFACE_PRESENT) != 0u && api->present == NULL))
        return HYR_SESSION_HOST_ACCESS_DENIED;
    return HYR_SESSION_HOST_OK;
}

HyrSessionHostStatus hyr_session_host_guard_init(
    HyrSessionHostGuard *guard, const HyrSessionHostLease *lease)
{
    HyrSessionHostStatus status;
    if (guard == NULL || lease == NULL) return HYR_SESSION_HOST_INVALID_ARGUMENT;
    status = validate_lease(lease);
    if (status != HYR_SESSION_HOST_OK) return status;
    memset(guard, 0, sizeof(*guard));
    guard->lease = *lease;
    guard->last_input_sequence = lease->input_sequence_floor;
    guard->last_tick_id = lease->tick_id_floor;
    guard->initialized = 1u;
    return HYR_SESSION_HOST_OK;
}

HyrSessionHostStatus hyr_session_host_guard_refresh(
    HyrSessionHostGuard *guard, const HyrSessionHostLease *lease)
{
    HyrSessionHostStatus status = validate_guard(guard);
    uint64_t previous_epoch;
    if (status != HYR_SESSION_HOST_OK) return status;
    status = validate_lease(lease);
    if (status != HYR_SESSION_HOST_OK) return status;
    previous_epoch = guard->lease.authority_epoch;
    if (lease->session_id != guard->lease.session_id ||
        lease->session_generation != guard->lease.session_generation ||
        lease->authority_epoch < previous_epoch ||
        lease->surface_generation < guard->lease.surface_generation ||
        lease->input_sequence_floor < guard->last_input_sequence ||
        lease->tick_id_floor < guard->last_tick_id ||
        !session_transition_allowed(guard->lease.state, lease->state) ||
        (lease->authority_epoch == previous_epoch &&
         lease->capabilities != guard->lease.capabilities) ||
        (surface_descriptor_changed(&guard->lease, lease) &&
         lease->surface_generation <= guard->lease.surface_generation))
        return HYR_SESSION_HOST_STALE;
    guard->lease = *lease;
    if (lease->authority_epoch > previous_epoch) {
        guard->last_input_sequence = lease->input_sequence_floor;
        guard->last_tick_id = lease->tick_id_floor;
    } else {
        if (lease->input_sequence_floor > guard->last_input_sequence)
            guard->last_input_sequence = lease->input_sequence_floor;
        if (lease->tick_id_floor > guard->last_tick_id)
            guard->last_tick_id = lease->tick_id_floor;
    }
    return HYR_SESSION_HOST_OK;
}

HyrSessionHostStatus hyr_session_host_admit_input(
    HyrSessionHostGuard *guard, uint64_t id, uint64_t generation,
    uint64_t epoch, uint64_t sequence, uint64_t tick_id, uint32_t event_count)
{
    HyrSessionHostStatus status = validate_guard(guard);
    if (status != HYR_SESSION_HOST_OK) return status;
    if (!authority_matches(&guard->lease, id, generation, epoch))
        return HYR_SESSION_HOST_STALE;
    if (guard->lease.state != HYR_SESSION_HOST_ACTIVE)
        return HYR_SESSION_HOST_BAD_STATE;
    if ((guard->lease.capabilities & HYR_HOST_CAP_INPUT_READ) == 0u)
        return HYR_SESSION_HOST_ACCESS_DENIED;
    if (sequence == 0u || sequence <= guard->last_input_sequence ||
        tick_id < guard->last_tick_id || tick_id < guard->lease.tick_id_floor)
        return HYR_SESSION_HOST_STALE;
    if (event_count == 0u || event_count > guard->lease.max_input_events_per_tick)
        return HYR_SESSION_HOST_QUOTA_EXCEEDED;
    guard->last_input_sequence = sequence;
    guard->last_tick_id = tick_id;
    return HYR_SESSION_HOST_OK;
}

HyrSessionHostStatus hyr_session_host_admit_present(
    const HyrSessionHostGuard *guard, const HyrSessionPresentRequest *request)
{
    uint64_t minimum_pitch, minimum_buffer;
    HyrSessionHostStatus status = validate_guard(guard);
    if (status != HYR_SESSION_HOST_OK) return status;
    if (request == NULL) return HYR_SESSION_HOST_INVALID_ARGUMENT;
    if (!authority_matches(&guard->lease, request->session_id,
        request->session_generation, request->authority_epoch) ||
        request->surface_id != guard->lease.surface_id ||
        request->surface_generation != guard->lease.surface_generation)
        return HYR_SESSION_HOST_STALE;
    if (guard->lease.state != HYR_SESSION_HOST_ACTIVE)
        return HYR_SESSION_HOST_BAD_STATE;
    if ((guard->lease.capabilities & HYR_HOST_CAP_SURFACE_PRESENT) == 0u)
        return HYR_SESSION_HOST_ACCESS_DENIED;
    if (request->width != guard->lease.surface_width ||
        request->height != guard->lease.surface_height ||
        request->pixel_format != guard->lease.pixel_format ||
        request->width == 0u || request->height == 0u ||
        !multiply_u64(request->width, UINT64_C(4), &minimum_pitch) ||
        request->pitch_bytes < minimum_pitch ||
        !multiply_u64(request->pitch_bytes, request->height, &minimum_buffer) ||
        request->buffer_bytes < minimum_buffer ||
        request->buffer_bytes < guard->lease.surface_buffer_bytes ||
        request->buffer_bytes > guard->lease.max_surface_bytes)
        return HYR_SESSION_HOST_INVALID_ARGUMENT;
    if (request->command_count > guard->lease.max_render_commands ||
        request->frame_time_us > guard->lease.max_frame_time_us)
        return HYR_SESSION_HOST_QUOTA_EXCEEDED;
    return HYR_SESSION_HOST_OK;
}

const char *hyr_session_host_status_name(HyrSessionHostStatus status)
{
    switch (status) {
        case HYR_SESSION_HOST_OK: return "ok";
        case HYR_SESSION_HOST_INVALID_ARGUMENT: return "invalid-argument";
        case HYR_SESSION_HOST_ABI_MISMATCH: return "abi-mismatch";
        case HYR_SESSION_HOST_STALE: return "stale";
        case HYR_SESSION_HOST_ACCESS_DENIED: return "access-denied";
        case HYR_SESSION_HOST_BAD_STATE: return "bad-state";
        case HYR_SESSION_HOST_QUOTA_EXCEEDED: return "quota-exceeded";
        default: return "unknown";
    }
}
