# HopeYouRise — engine core evolution

**Canonical engine architecture:** `.architecture/system-core.v1.json`  
**Human overview:** `SYSTEM_CORE.md`  
**Validation:** `python tools/validate_system_core.py`

The former 0–100 roadmap is now represented by 101 requirement records grouped by the engine's ten capability areas and attached to the five owned system-core modules. Every record retains its stable stage ID, percentage position, title, module key, owner, maturity, predecessor, acceptance criterion and original display marker.

The 0–100 numbering is an ordering coordinate, not a completion percentage. The maturity values remain `planned`, `specified`, `delegated`, `partial` or `reference_policy`; none is silently promoted by migration.

## Engine boundaries

HopeYouRise is the reusable engine. Potreby and other games remain separate consumers. The engine owns world/entity lifecycle, deterministic simulation, collision primitives, system graph, replay and renderer contracts. Audio, GPU, input and platform effects remain behind host adapters; roadmap records for delegated capabilities do not create duplicate subsystems or imply completed support.

The Reaper `.rpr` catalog and conformance test remain as a compatibility surface for stage IDs and predecessor validation. The system-core graph is the current source of subsystem ownership and integration order. A capability is complete only when its owning code and relevant tests provide evidence.
