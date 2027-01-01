# HopeYouRise — technology stack and ownership v1

**Product:** HopeYouRise  
**Engine runtime:** HYR  
**Task:** 2027-01-01-hyr-engine-consolidation  
**Rule:** one authoritative owner per mutable capability.

## Language selection

| Language | Assigned responsibility | Status in this increment |
|---|---|---|
| **C17** | The standalone HYR runtime: bounded world storage, entity lifecycle, fixed-step simulation, physics foundations, render intent, CPU reference rendering, scenes, animation and replay primitives. | Existing canonical runtime; the editor bridge is added in this increment. |
| **Reaper** | Game and scene policy, gameplay semantics, typed authoring commands, validation and deterministic game rules. | Canonical policy/toolchain owner in the portfolio. |
| **C# / .NET 10** | The desktop authoring editor, inspectors, hierarchy, document workflow, timeline, project UX and host-side file dialogs. | Avalonia desktop vertical slice in this increment. |
| **C++20** | Optional isolated native provider only where a concrete platform API or third-party SDK requires C++ interop. Never a second HYR world or gameplay runtime. | Reserved; no C++ core rewrite is planned. |
| **Rust** | Optional offline asset-cooking, package verification or bounded worker process after a measurable need exists. | Reserved; not a runtime dependency today. |
| **Zig** | Optional cross-target toolchain and reproducible build orchestration where it replaces an actual build-system gap. | Reserved; not required by the first build. |

Python is not part of the engine runtime or editor stack. LuaJIT/Luau is not selected: Reaper already owns the source-language and gameplay-policy role. TypeScript/Electron is not selected for the first desktop editor because C# / Avalonia is the chosen native authoring surface.

The six-language ceiling is an interoperability plan, not a mandate to compile six languages into every game. HYR's only mutable simulation implementation remains the C17 library. Optional providers must use versioned C ABIs and prove a capability that is not already owned elsewhere.

## Audio is a portfolio-owned service

HYR does not include an audio mixer, DSP graph, codec, sample bank or device callback.

- Reaper/gameplay emits semantic cue IDs only after the authoritative state transition.
- VentuSample owns cue-to-asset mapping, samples, instruments, DSP, mixing, offline rendering and audio project data.
- Duck (DAK) owns device enumeration, session permissions, output stream lifecycle and host presentation.
- The cue contract records game tick and sequence, not device timing. Audio latency must never advance or mutate simulation state.

## Platform and game ownership

- HopeYouRise/HYR owns the reusable world and scene model for games that select HYR as their simulation authority.
- Reaper owns gameplay policy and source-language semantics.
- Duck owns host services: monotonic clock, input, session, process, window/surface, compositor and device-provider lifecycle.
- A consuming game owns its rules, roster, campaign, authored content and balance.
- Potreby remains an independent game. It may provide a read-only snapshot to HYR tooling, but HYR must not rewrite Potreby's authoritative match state.

## Single-authority rule

A running game has exactly one mutable simulation world. For a HopeYouRise-native game, HYR is authoritative and Duck is a host provider. For a DAK-native game, DAK's game runtime may be authoritative and HYR may receive only a read-only presentation snapshot. Never update the same game state through both worlds or run two competing ECS/scheduler owners.

## Provider admission

C++ or Rust code may enter only behind a versioned provider contract with:
- explicit ABI version and structure size;
- caller-owned memory, capacity and alignment rules;
- generation-qualified resources;
- bounded error and cancellation behavior;
- host-issued capabilities for any OS/device operation;
- focused tests and measured target evidence.

A descriptor, FFI declaration or placeholder backend is not proof of native rendering or hardware capability.
