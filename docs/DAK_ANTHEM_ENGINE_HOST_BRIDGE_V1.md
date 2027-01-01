# DAK Anthem — HopeYouRise Engine Host Bridge v1

**Owner:** HopeYouRise owns the reusable C17 game engine: deterministic simulation, entity/runtime primitives, renderer contracts and bounded execution. DAK Anthem owns mobile OS lifecycle, display surfaces, input providers, audio endpoints, device discovery, permissions and application lifecycle.

## Bridge responsibilities

The HYR host adapter maps platform-independent engine requests to a host-provided surface, monotonic clock, normalized input events, audio endpoint descriptors and lifecycle notifications. The engine must not open mobile device nodes, enumerate radios, manage app permissions, change power state or assume a process remains resident.

## Surface contract

A surface descriptor contains a stable session-local ID, logical width/height, pixel density, color format, safe insets, orientation and optional posture. Surface destruction invalidates all handles; recreation increments a generation counter so old swapchain or framebuffer handles cannot be reused.

## Input and time

Input events use monotonic timestamps and explicit cancellation. The host clock must be monotonic within a session. Suspend/resume produces a discontinuity event; the engine receives a new timebase or explicit paused interval instead of assuming that frame time advanced normally.

## Lifecycle and resource budget

The host reports foreground/visible/background/suspended/resuming/terminated transitions. HYR may checkpoint engine-owned state within a caller-supplied byte/time budget and must be able to recreate volatile rendering resources after resume. The host decides whether the app can continue running.

## Rendering and thermal policy

The engine reports target frame duration and capability requirements but does not dictate the OS scheduler or thermal policy. The mobile host may change refresh rate, resolution, surface size or GPU availability; HYR must handle device-loss and bounded reinitialization.

## Non-goals

This bridge does not make HYR a mobile operating system, add a phone launcher, or transfer display/audio/input drivers into the engine. It allows games using HYR to consume DAK Anthem as one qualified host platform alongside other host platforms.
