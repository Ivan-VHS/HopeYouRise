# Duck OS host integration

HYR is an unprivileged C17 library. Duck OS is a possible host/platform provider; it owns session authority, monotonic clock source, physical input acquisition, window/surface lifecycle, presentation, device providers and process/package lifecycle.

## Required frame transaction

1. The host provides a monotonic timestamp and validates session generation/authority.
2. A focused input provider returns a bounded, ordered batch tagged with target ticks and device generations.
3. The host validates and atomically submits the batch.
4. HYR advances by a bounded number of fixed ticks.
5. The host revalidates render/present rights, leases a caller-owned ARGB8888 surface, validates dimensions/pitch/byte capacity, invokes render and presents.
6. Any provider or validation failure is surfaced to the session owner; it must not be silently skipped.

The host boundary is user-space. HYR must not be loaded into a kernel, poll HID directly, create windows, enumerate GPUs, open sockets or mint its own capabilities.

## Upstream implementation references

The Duck repository contains a separate host adapter and contracts. They are linked here, not copied into this repository, because that repository's LICENSE currently grants no general redistribution or reuse permission:

- [HYR host API header](https://github.com/Ivan-VHS/DAK/blob/main/include/dak/hyr/host.h)
- [HYR engine adapter header](https://github.com/Ivan-VHS/DAK/blob/main/include/dak/hyr/engine_adapter.h)
- [HYR host session implementation](https://github.com/Ivan-VHS/DAK/blob/main/native/services/hyr_host/hyr_host.c)
- [HYR engine adapter implementation](https://github.com/Ivan-VHS/DAK/blob/main/native/services/hyr_host/engine_adapter.c)
- [Host API schema](https://github.com/Ivan-VHS/DAK/blob/main/contracts/hyr/host-api.v1.json)
- [Integration manifest](https://github.com/Ivan-VHS/DAK/blob/main/contracts/hyr/integration.v1.json)
- [User-space integration design](https://github.com/Ivan-VHS/DAK/blob/main/docs/HYR_USER_SPACE_INTEGRATION_V1.md)

The documented adapter validates ABI version, session generation, authority epoch, input ordering, fixed-step budget and surface bounds. It is not itself a capability issuer, real device provider, window manager, compositor or proof of a running game session.

## Qualification gates

- Bind the adapter to a real Duck process/session and capability provider.
- Test input focus changes, device removal/re-creation and timestamp/sequence ordering.
- Bind a real window/surface provider and validate resize, suspend, present failure and surface loss.
- Measure CPU frame-time percentiles on named targets.
- Keep privileged scheduling, DMA, GPU and memory mechanisms behind Duck's own authorized system interfaces.
- Test the standalone HYR target without any Duck headers or libraries.
