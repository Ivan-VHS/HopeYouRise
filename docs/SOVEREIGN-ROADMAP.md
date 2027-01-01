# HopeYouRise — Sovereign Roadmap 2027.1

**Срез единого портфельного плана; не самостоятельная дорожная карта.**  
Канонический источник: [Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
Машинный реестр: [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
Локальная привязка: sovereign-roadmap.binding.v1.json  
Репозиторий: Ivan-VHS/HopeYouRise · версия 2027.1

## Роль и границы

**Роль:** Reusable C17 game engine; not a game.  
**Фокус:** Deterministic simulation, world/entity primitives, collision, CPU reference rendering, serialization, input and rollback foundations.

- Keep engine APIs game-agnostic; Potreby is a separate consumer.
- Keep deterministic fixed-step simulation and stable state hashing.
- Do not claim GPU/renderer/rollback maturity without target evidence.
- Do not add audio-production modules; consume approved assets/events where needed.

## Общая очередь фаз

S0 — инвентаризация и консолидация → S1 — Reaper semantics/toolchain → S2 — безопасная межрепозиторная автоматизация → S3 — OS/hardware → S4 — исследования и workbenches → S5 — game engine/game client → S6 — релизы и независимая проверка.

## Задачи этого репозитория

### HYR-001 — Freeze reusable C17 engine core and public API boundaries
Фаза: S5 · Статус: planned  
Зависимости: нет  
Приёмка: game-agnostic API and ABI tests; no Potreby-specific rules in engine

### HYR-002 — Harden deterministic world, entities, collision and physics
Фаза: S5 · Статус: planned  
Зависимости: HYR-001  
Приёмка: fixed-step, entity generations, collision edge cases and state hash tests

### HYR-003 — Verify CPU reference renderer and render-command contract
Фаза: S5 · Статус: planned  
Зависимости: HYR-001  
Приёмка: golden frames and bounded texture/resource tests

### HYR-004 — Complete asset, scene, input and animation data workflows
Фаза: S5 · Статус: planned  
Зависимости: HYR-002, HYR-003  
Приёмка: versioned serialization, deterministic input and animation fixtures

### HYR-005 — Verify replay/rollback foundations and consuming game integration
Фаза: S5 · Статус: planned  
Зависимости: HYR-002, HYR-004  
Приёмка: same inputs yield same digest; Potreby consumer integration evidence

Статус verified возможен только на точном commit с реализацией, свежими успешными обязательными checks и artifact/test evidence с SHA-256. Локальный файл — генерируемый срез; порядок меняется только в каноническом Reaper JSON.
