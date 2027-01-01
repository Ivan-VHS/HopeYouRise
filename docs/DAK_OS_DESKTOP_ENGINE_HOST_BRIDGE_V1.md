# DAK OS desktop host bridge v1 for HopeYouRise

**Engine owner:** HopeYouRise (HYR), reusable C17 game engine.  
**Desktop host owner:** DAK OS.  
**Mobile host:** DAK Anthem remains a separate platform and keeps its own bridge contract.

## Boundary

HYR owns simulation, entity identity, fixed-step state, collision and render intent. DAK OS owns process lifecycle, capability issuance, monotonic time, normalized input, window/surface lifetime, GPU/device access and resource enforcement. The engine does not create processes, enumerate devices, access kernel interfaces or open audio devices.

The DAK/Potreby v1 lease is consumed by the DAK/Potreby C17 guard. A DAK host adapter maps that verified lease into the platform-neutral HYR host API. HYR does not parse the DAK kernel catalog or claim that the DAK privileged provider already exists.

## Session mapping

- `session_id`, `session_generation`, `authority_epoch` become the host-session identity and revocation epoch.
- The host provides a monotonic tick at the declared fixed-step rate. Potreby uses 60 Hz; other HYR clients may use a host-approved rate supported by their simulation profile.
- Input is delivered as bounded `HyrInputEvent` batches with monotonic sequence and tick values.
- Presentation is submitted as bounded HYR draw-command and texture views against a host-owned surface identified by ID and generation.
- Background, suspended and revoked states stop input/presentation admission. Surface recreation increments generation; a stale frame cannot be submitted.

## Engine API

`hyr/hyr_session_host.h` adds a versioned host callback table and lease guard. It validates callback presence against declared capabilities, checks session and surface generations, rejects input replays, enforces input/render budgets and accepts lifecycle refreshes only when generations and watermarks do not move backwards.

The API validates a host-provided table; it does not authenticate the provider. The caller must only use a callback table issued by a trusted platform adapter.

## Non-goals

This bridge does not merge desktop DAK OS and mobile DAK Anthem, does not embed an OS or launcher into HYR, and does not transfer audio/DSP into the engine. Potreby emits semantic audio cue intent; DAK may route it to VentuSample through a separate host-owned service.
