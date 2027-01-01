# Ecosystem integration map

Each integration has a bounded role and a path-backed artifact. HYR remains independently buildable; adapters do not create duplicate authorities.

| Repository | Contribution to HopeYouRise |
|---|---|
| Reaper | Language-facing scene, render, gameplay and delivery contracts |
| Potreby | Separate reference fighting game, never part of the engine core |
| Duck / DAK | OS host boundary; references and contracts only while source reuse is not licensed |
| Pytyliki | Native validation and optional low-level physics/provider boundary |
| OPlague | Read-only GPU/device evidence and diagnostics |
| Kaskad | Numerical oracle and deterministic fixtures |
| SAM | Provenance/delivery audit and CI evidence |
| Kungen | Martial-motion metadata and animation handoff |
| DIND | Cinematic and motion authoring handoff contract only |
| Noi | Offline visual asset inspection and render regression evidence |
| Builder-UPT | Reproducible build plans and artifact receipts |
| VentuSample | External audio authoring/DSP and licensed asset handoff |

No repository is labelled “not applicable”. Where copying code is not permitted or the license is unclear, the contribution is a real local interface contract, schema, fixture or verification artifact rather than an unauthorized source copy.
