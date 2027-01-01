# Reaper runtime adoption

Reaper is the mandatory language-runtime authority for source files with the extensions `.ptl`, `.opl`, `.ka`, `.gdr` and `.most`. The authoritative cross-repository contract is maintained in [Reaper](https://github.com/Ivan-VHS/Reaper/blob/main/language/reaper-required-runtime-formats.v1.json).

## Engine ownership

HopeYouRise remains a reusable C17 game engine. Reaper governs source identity, format admission, workflow semantics, diagnostics, capability policy and release orchestration. The deterministic fixed-step simulation, entity/world storage, collision queries and CPU reference renderer remain owned by the native C17 engine.

## Format boundaries

| Format | Adapter | Engine-specific purpose |
|---|---|---|
| `.ptl` | Pytyliki C11 | Bounded offline numeric/test workers; never the fixed-step hot path |
| `.opl` | OPlague | Read-only inspection of manifests and artifact evidence |
| `.ka` | Reaper KA | Ukrainian engine workflow and release policy |
| `.gdr` | GodRa | Mathematical models and proof obligations; syntax-only until IR lowering and checkers exist |
| `.most` | Reaper MOST | Russian engine workflow and release policy |

Unknown formats fail closed. There is no implicit runtime fallback. Unsupported syntax must produce a stable diagnostic. A parsed GodRa proposition or a finite simulation test is not a proof of a universal property.

## Verification

Run:

```sh
node tools/validate_reaper_runtime_adoption.mjs
node --test tests/reaper-runtime-adoption.test.mjs
```

The CI workflow runs both checks on pushes and pull requests. The contract records adapter routes and exact argv commands; it does not claim that all five formats already have complete native execution backends.
