# HopeYouRise — Sovereign Roadmap 2027.1

**Локальный срез единого портфельного плана; не самостоятельная дорожная карта.**  
Канонический источник: [Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
Машинный реестр: [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
Локальная привязка: [sovereign-roadmap.binding.v1.json](sovereign-roadmap.binding.v1.json)  
Репозиторий: Ivan-VHS/HopeYouRise · SHA источника `c34b5f187a8f27f731089bf490698934e52e8b80`

## Роль и границы

**Reusable C17 game engine; not a game**  
Deterministic simulation, world/entity primitives, collision, CPU reference rendering, serialization, input and rollback foundations.



## Единый порядок фаз

S0 — инвентаризация → S1 — Reaper semantics/toolchain → S2 — безопасная автоматизация и SVG quality gate → S3 — OS/hardware evidence → S4 — research/workbenches → S5 — game engine/game → S6 — releases/independent verification.

## Задачи владельца

### HYR-001 — Freeze reusable C17 engine core and public API boundaries
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** нет  
**Приёмка:** game-agnostic API and ABI tests; no Potreby-specific rules in engine

### HYR-002 — Harden deterministic world, entities, collision and physics
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** HYR-001  
**Приёмка:** fixed-step, entity generations, collision edge cases and state hash tests

### HYR-003 — Verify CPU reference renderer and render-command contract
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** HYR-001  
**Приёмка:** golden frames and bounded texture/resource tests

### HYR-004 — Complete asset, scene, input and animation data workflows
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** HYR-002, HYR-003  
**Приёмка:** versioned serialization, deterministic input and animation fixtures

### HYR-005 — Verify replay/rollback foundations and consuming game integration
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** HYR-002, HYR-004  
**Приёмка:** same inputs yield same digest; Potreby consumer integration evidence

### HYR-006 — Stabilize HopeYouRise Studio editor-to-engine ABI and project contract
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** HYR-001, HYR-004  
**Приёмка:** editor/engine public ABI, version negotiation, native bridge ownership/lifecycle, project serialization and compatibility policy are documented and covered by native plus editor consumer fixtures; editor is not represented as GPU-capable without provider evidence

## Глобальное правило SVG

Каждый SVG во всех репозиториях должен быть не менее 209920 байт (205 × 1024). Файл остаётся валидным, визуальный результат и доступность сохраняются; увеличивать размер бессмысленным padding запрещено. Проверку и критерии ведёт RPR-014 в каноническом реестре.

## Завершение

verified требует реализации на точном commit, свежих обязательных checks и artifact/test evidence с SHA-256. Отсутствующие, пропущенные или устаревшие проверки не считаются PASS. Приоритеты, зависимости и статус меняются только в каноническом реестре Reaper.
