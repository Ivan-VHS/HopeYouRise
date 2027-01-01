#include "hyr/hyr_session_host.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static int clock_provider(void *context, const HyrSessionHostLease *lease, uint64_t *tick)
{ (void)context; (void)lease; if (tick == NULL) return 0; *tick = 1u; return 1; }
static int input_provider(void *context, const HyrSessionHostLease *lease,
    HyrInputEvent *events, uint32_t capacity, uint32_t *count)
{ (void)context; (void)lease; (void)events; (void)capacity; if (count == NULL) return 0; *count = 0u; return 1; }
static int present_provider(void *context, const HyrSessionHostLease *lease,
    const HyrDrawCommand *commands, uint32_t count,
    const HyrTextureSlot *textures, uint32_t texture_count)
{ (void)context; (void)lease; (void)commands; (void)count; (void)textures; (void)texture_count; return 1; }

static HyrSessionHostLease valid_lease(void)
{
    HyrSessionHostLease lease = {0};
    lease.struct_size = (uint32_t)sizeof(lease);
    lease.abi_major = HYR_SESSION_HOST_ABI_MAJOR;
    lease.abi_minor = HYR_SESSION_HOST_ABI_MINOR;
    lease.state = HYR_SESSION_HOST_ACTIVE;
    lease.tick_rate_hz = 60u;
    lease.session_id = 7u;
    lease.session_generation = 2u;
    lease.authority_epoch = 3u;
    lease.capabilities = HYR_HOST_CAP_ACTIVE_REQUIRED;
    lease.surface_id = 9u;
    lease.surface_generation = 4u;
    lease.surface_width = 1280u;
    lease.surface_height = 720u;
    lease.surface_pitch_bytes = 5120u;
    lease.pixel_format = HYR_SESSION_HOST_ARGB8888;
    lease.surface_buffer_bytes = UINT64_C(3686400);
    lease.max_surface_bytes = UINT64_C(16777216);
    lease.max_memory_bytes = UINT64_C(536870912);
    lease.max_input_events_per_tick = 64u;
    lease.max_render_commands = 8192u;
    lease.max_frame_time_us = 25000u;
    lease.max_workers = 8u;
    return lease;
}

static void test_api_and_lease_contract(void)
{
    HyrSessionHostLease lease = valid_lease();
    HyrSessionHostApi api = {0};
    api.struct_size = (uint32_t)sizeof(api);
    api.abi_major = HYR_SESSION_HOST_ABI_MAJOR;
    api.abi_minor = HYR_SESSION_HOST_ABI_MINOR;
    api.capabilities = lease.capabilities;
    api.read_clock = clock_provider;
    api.read_input = input_provider;
    api.present = present_provider;
    assert(hyr_session_host_api_validate(&api, &lease) == HYR_SESSION_HOST_OK);
    api.present = NULL;
    assert(hyr_session_host_api_validate(&api, &lease) == HYR_SESSION_HOST_ACCESS_DENIED);
    api.present = present_provider;
    lease.tick_rate_hz = 0u;
    assert(hyr_session_host_api_validate(&api, &lease) == HYR_SESSION_HOST_INVALID_ARGUMENT);
}

static void test_generation_input_and_surface_admission(void)
{
    HyrSessionHostLease lease = valid_lease();
    HyrSessionHostGuard guard;
    HyrSessionPresentRequest request = {
        7u, 2u, 3u, 9u, 4u, 1280u, 720u, 5120u,
        HYR_SESSION_HOST_ARGB8888, UINT64_C(3686400), 1000u, 18000u
    };
    assert(hyr_session_host_guard_init(&guard, &lease) == HYR_SESSION_HOST_OK);
    assert(hyr_session_host_admit_input(&guard, 7u, 2u, 3u, 1u, 1u, 4u) == HYR_SESSION_HOST_OK);
    assert(hyr_session_host_admit_input(&guard, 7u, 2u, 3u, 1u, 1u, 4u) == HYR_SESSION_HOST_STALE);
    assert(hyr_session_host_admit_input(&guard, 7u, 2u, 2u, 2u, 2u, 4u) == HYR_SESSION_HOST_STALE);
    assert(hyr_session_host_admit_input(&guard, 7u, 2u, 3u, 2u, 2u, 65u) == HYR_SESSION_HOST_QUOTA_EXCEEDED);
    assert(hyr_session_host_admit_present(&guard, &request) == HYR_SESSION_HOST_OK);
    request.surface_generation = 3u;
    assert(hyr_session_host_admit_present(&guard, &request) == HYR_SESSION_HOST_STALE);
    request.surface_generation = 4u;
    request.command_count = 8193u;
    assert(hyr_session_host_admit_present(&guard, &request) == HYR_SESSION_HOST_QUOTA_EXCEEDED);
    request.command_count = 1u;
    request.pitch_bytes = 16u;
    assert(hyr_session_host_admit_present(&guard, &request) == HYR_SESSION_HOST_INVALID_ARGUMENT);
}

static void test_refresh_and_suspend(void)
{
    HyrSessionHostLease lease = valid_lease(), next;
    HyrSessionHostGuard guard;
    assert(hyr_session_host_guard_init(&guard, &lease) == HYR_SESSION_HOST_OK);

    next = lease;
    next.input_sequence_floor = 1u;
    next.tick_id_floor = 1u;
    assert(hyr_session_host_guard_refresh(&guard, &next) == HYR_SESSION_HOST_OK);
    assert(hyr_session_host_admit_input(&guard, 7u, 2u, 3u, 1u, 1u, 1u) == HYR_SESSION_HOST_STALE);

    next.capabilities &= ~(uint64_t)HYR_HOST_CAP_SURFACE_PRESENT;
    assert(hyr_session_host_guard_refresh(&guard, &next) == HYR_SESSION_HOST_STALE);
    next = lease;
    next.input_sequence_floor = 1u;
    next.tick_id_floor = 1u;
    next.surface_width = 1920u;
    next.surface_height = 1080u;
    next.surface_pitch_bytes = 7680u;
    next.surface_buffer_bytes = UINT64_C(8294400);
    assert(hyr_session_host_guard_refresh(&guard, &next) == HYR_SESSION_HOST_STALE);
    next.surface_generation = 5u;
    assert(hyr_session_host_guard_refresh(&guard, &next) == HYR_SESSION_HOST_OK);

    next.authority_epoch = 4u;
    next.state = HYR_SESSION_HOST_SUSPENDED;
    assert(hyr_session_host_guard_refresh(&guard, &next) == HYR_SESSION_HOST_OK);
    assert(hyr_session_host_admit_input(&guard, 7u, 2u, 4u, 2u, 2u, 1u) == HYR_SESSION_HOST_BAD_STATE);

    next.state = HYR_SESSION_HOST_REVOKED;
    next.capabilities = 0u;
    next.authority_epoch = 5u;
    assert(hyr_session_host_guard_refresh(&guard, &next) == HYR_SESSION_HOST_OK);
    next.state = HYR_SESSION_HOST_ACTIVE;
    next.capabilities = HYR_HOST_CAP_ACTIVE_REQUIRED;
    next.authority_epoch = 6u;
    assert(hyr_session_host_guard_refresh(&guard, &next) == HYR_SESSION_HOST_STALE);
}
int main(void)
{
    test_api_and_lease_contract();
    test_generation_input_and_surface_admission();
    test_refresh_and_suspend();
    puts("HYR_SESSION_HOST_V1:PASS");
    return 0;
}
