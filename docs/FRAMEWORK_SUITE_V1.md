# HopeYouRise Framework Suite v1

## Purpose

The nine named frameworks form one coordinated extension layer around the existing bounded C17 runtime. They do not replace the authoritative world, deterministic event queue, system dependency graph, renderer-neutral draw list, replay codec or host boundary.

All new runtime structures are caller-owned and bounded. No framework silently allocates, creates threads, opens files, loads native code, accesses devices, performs network I/O or embeds an audio engine.

## Framework ownership

| Name | Engine responsibility | Main API / owner | Explicit non-goal |
|---|---|---|---|
| **OPE-N** | Deterministic phase pipeline façade over the canonical system graph | hyr_ope_n.h; reuses hyr_system_graph.h | A second system graph, implicit worker pool or asynchronous task runtime |
| **j-callback** | Typed event callback dispatch with generation-safe subscription tokens | hyr_framework_suite.h; hyr_callback_* | Replacing the event queue or silently retrying callbacks |
| **j-novell** | Data-driven branching narrative graph and flag transitions | hyr_novell.h; hyr_novell_* | Owning game dialogue, story text, localization or quest lore |
| **KLINI** | Deterministic interaction candidate selection | hyr_klini.h; hyr_klini_select | Mutating entities, applying game actions or performing physics queries itself |
| **Next-gen Actual** | Capability/evidence admission and dependency closure | hyr_framework_suite.h; hyr_capability_* | Treating a descriptor or roadmap item as proof of a working provider |
| **New Modern Beast** | Host-fed performance and memory budget accounting | hyr_framework_suite.h; hyr_beast_* | Owning a clock, GPU timer, allocator, scheduler or automatic quality scaler |
| **CodeHH** | Stable numeric diagnostics in a bounded queue | hyr_framework_suite.h; hyr_diagnostic_* | Replacing the compiler, static analyzer or test runner |
| **UUUX** | Semantic UI node model, accessibility labels and deterministic focus navigation | hyr_uuux.h; hyr_uuux_* | Owning visual layout, text shaping, localization catalogs or drawing |
| **Passife OPEN** | Passive extension registration and explicit event delivery | hyr_framework_suite.h; hyr_extension_* | Loading third-party native code, sandboxing it or granting OS privileges |

The public labels are preserved as supplied. The responsibility descriptions above are the initial engine definitions for those labels.

## Runtime composition

- Host adapters normalize input and publish tick-indexed events to HyrEventBus.
- j-callback dispatches explicit event deliveries to registered engine/game handlers.
- Passife OPEN dispatches only host-admitted extension callbacks.
- OPE-N runs the canonical phases: input, pre-simulation, simulation, physics, gameplay, presentation and render.
- KLINI selects a generation-qualified interaction candidate; the game validates and executes the resulting action.
- j-novell applies a deterministic narrative branch after the game submits a valid choice.
- UUUX supplies semantic focus and activation results to a host UI provider.
- New Modern Beast receives host-measured CPU/GPU/memory samples.
- CodeHH records structured diagnostics.
- Next-gen Actual checks required capability evidence before a build/profile is admitted.

## Contracts and behavior

### OPE-N

OPE-N wraps the existing HyrSystemPlan; it does not create a parallel scheduler. Systems retain phase, resource read/write masks and explicit dependencies. Build rejects cycles and missing dependencies using the existing graph builder. Run accepts strictly increasing tick values and exposes the canonical run report. A tick is consumed even when a system callback fails, so a partially executed phase graph cannot be replayed accidentally; the caller must restore/rebuild state explicitly before starting a new run. The host remains responsible for actual parallel execution; current batches are dependency/resource information, not a promise that work is already parallelized. A failing callback stops the plan; completed work is reported and is not automatically retried.

### j-callback

Callbacks are synchronous and receive a read-only HyrEvent. Matching subscriptions are invoked in stable slot/registration order. A callback failure stops the current dispatch and reports the failing owner and number already delivered. Subscribe, unsubscribe and nested dispatch are rejected while a dispatch is active. The caller explicitly drains HyrEventBus and decides how to handle a failed dispatch; the router never hides retries or duplicates events.

### j-novell

A graph contains at most 64 nodes and each node contains at most four choices. Choices use stable numeric IDs, a target node, required/forbidden flag masks and set/clear masks. Graph validation checks unique node/choice IDs, valid targets, contradictory predicates and terminal-node shape. Choice enumeration is all-or-nothing when the output buffer is short. A locked choice changes no state. The graph stores no prose: the consuming game resolves IDs to its own narrative and localized text.

### KLINI

A query supplies allowed action bits, required/forbidden candidate flags and a maximum squared distance. Candidate admission requires a nonzero entity generation and interaction ID. The winner is selected by priority descending, distance ascending, entity slot ascending, generation ascending and interaction ID ascending. The module only returns a generation-qualified target; the game validates it again before performing an action.

### Next-gen Actual

Capability IDs map to bit positions 1–64. Every required capability and its dependency closure must have all four evidence flags: declared, implemented, tested and qualified. Missing capabilities, incomplete evidence and dependency cycles fail admission with a report identifying the first deterministic failure. CI remains the source of test/build evidence; the runtime registry only consumes evidence supplied by the build or host.

### New Modern Beast

The host supplies CPU nanoseconds, optional GPU nanoseconds and memory bytes. The tracker maintains a 1/16 exponential moving average for CPU/GPU timing, observed peaks and over-budget counters against the supplied budget. A zero GPU sample means that timing is unavailable, not zero GPU cost. Samples are observational and do not alter simulation state.

### CodeHH

The diagnostic queue holds 128 records and never silently overwrites old entries. Each entry carries a stable numeric code, subsystem, severity, tick, object ID and two compact details. On capacity exhaustion the producer receives an explicit error and must decide whether to drain, defer or escalate.

Initial numeric code catalog:

| Code | Meaning |
|---:|---|
| 1001 | Invalid framework argument or descriptor |
| 1002 | Bounded capacity exhausted |
| 1101 | Stale generation-qualified token |
| 1201 | Callback handler failed |
| 1301 | Invalid narrative graph |
| 1302 | Narrative choice is locked |
| 1401 | No valid interaction candidate |
| 1501 | Required capability evidence is incomplete |
| 1502 | Capability dependency cycle |
| 1601 | CPU budget exceeded |
| 1602 | GPU budget exceeded |
| 1603 | Memory budget exceeded |
| 1701 | Extension ABI mismatch |
| 1702 | Extension requested an ungranted capability |
| 1801 | No focusable UI target |

The numeric catalog is versioned documentation. Applications should not reuse assigned IDs; additional diagnostics require a catalog update and tests.

### UUUX

A tree holds at most 128 semantic nodes. Each node has a stable ID, parent ID, localized/accessibility label key, role, tab index and visible/enabled/focusable state. Focus ordering is tab index then node ID; movement wraps deterministically. Activation returns semantic identity only. The UI provider owns geometry, rendering, text, localization, screen-reader bridge and controller-specific presentation.

### Passife OPEN

The host registers a descriptor with the current ABI major/minor, a requested capability mask and an event callback. Registration rejects duplicate IDs, ABI mismatch and any requested bit not included in the host grant mask. Extensions are enumerated passively and run only when the host explicitly dispatches an event. Registration does not load a shared library, validate untrusted native code or grant the extension direct OS access. A future sandboxed module loader must be a separate host/provider project with its own security review.

## Cross-framework safety invariants

- The HYR world remains the only mutable world when HYR-owned simulation mode is selected.
- Event ordering remains tick/sequence-based; callback delivery cannot reorder the event queue.
- Narrative and interaction state use stable IDs and bounded integer data.
- UI focus, profiling samples and diagnostics never advance authoritative simulation ticks.
- Extension registration is metadata admission, not a code execution or trust boundary.
- No audio/DSP/mixer module is added to HYR; game cue intent remains external.
- Every capacity, stale handle, invalid descriptor, cycle and callback failure is observable and testable.

## Build and test

From the repository root, configure engine/hyr with BUILD_TESTING=ON, build the target and run CTest. The dedicated test_framework_suite target covers each new framework's principal success and rejection paths. Full release qualification still requires the repository CI matrix and target-platform evidence.
