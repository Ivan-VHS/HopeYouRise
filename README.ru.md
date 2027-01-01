<!-- HopeYouRise README · Русский · top-tier repository identity v1 -->
<div align="center">

# HopeYouRise — переиспользуемый игровой движок на C17

**Детерминированная симуляция, ограниченные примитивы среды исполнения и переносимая интеграция игр.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Runtime-C17-171717?style=for-the-badge" alt="C17 runtime" />
<img src="https://img.shields.io/badge/Simulation-Deterministic-d4af37?style=for-the-badge" alt="Deterministic simulation" />
<img src="https://img.shields.io/badge/Renderer-CPU%20reference-171717?style=for-the-badge" alt="CPU reference renderer" />
</div>

## Обзор

HopeYouRise (HYR) — самостоятельный переиспользуемый проект игрового движка, а не приложение конкретной игры. Его ограниченная среда исполнения на C17 предоставляет детерминированную симуляцию, управление сущностями, эталонный CPU-рендерер, запросы столкновений и контракты интеграции. Игры, использующие HYR, самостоятельно определяют персонажей, правила, уровни, авторские ресурсы, кампании и баланс.

## Возможности среды исполнения

- Основа мира и сущностей: память мира под управлением вызывающей стороны, сущности с поколениями и ограниченная симуляция с фиксированным шагом Q16.16.
- Детерминированное состояние: стабильное хеширование состояния и предсказуемая генерация команд отрисовки.
- Эталонный CPU-рендерер: формат ARGB8888, регистрация текстур и ограниченный импорт BMP.
- Основы столкновений: реакция на контакты 2D AABB и примитивы контактов/запросов 3D AABB.
- Средства визуализации: нативные CPU-алгоритмы 2D/3D и ограниченный каталог из 35 графических техник.
- Анимация и сцены: покадровая анимация спрайтов, сериализация сцен и история команд редактирования.
- Примитивы rollback: снимки состояния и основы временной шкалы ввода для детерминированного воспроизведения.
- Подсистема ввода: безопасные по поколениям слоты устройств, ограниченные события, привязки действий, SOCD и распознавание движений по тактам.
- Симуляция файтинга: данные окон движений, разделение hitbox/hurtbox/pushbox, столкновения и размены, блок, hitstop, оглушение, классы отмены и квитанции событий.
- Utility AI, частицы и камеры на основе ограниченных примитивов среды исполнения.

## Модель интеграции движка

```text
Контент и правила игры → игровая политика и контракты Reaper → среда исполнения HopeYouRise C17 → детерминированная симуляция и эталонный CPU-рендеринг → службы окна, ввода, часов и устройств от хоста.
```

## Быстрый старт

Для отдельного движка нужны CMake 3.16+ и компилятор с поддержкой C17. Редактор требует .NET 10 и совместимую среду Avalonia. Необязательная проверка Zig использует Zig 0.17.1. Для набора интеграционных контрактов нужен CLI/runtime Reaper.

## Сборка нативной среды

Соберите и проверьте отдельную нативную среду исполнения:

```bash
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Настольный редактор

Соберите и запустите настольный редактор:

```bash
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

Библиотека hyr_editor_bridge для нужной платформы должна находиться в каталоге native выходных файлов редактора либо выбираться через переменную среды HYR_NATIVE_LIBRARY.

## Проверка Reaper

```bash
reaper integrations/reaper/tests/portfolio_conformance.rpr
```

Optional Zig 0.17.1 numeric/geometry conformance:

```bash
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

## Границы и зрелость

Текущая среда исполнения не заявляет о полноценном аппаратном GPU-рендерере, универсальном редакторе 3D-сцен, непрерывном обнаружении столкновений произвольных форм, шарнирах, производственной навигации, полном конвейере подготовки ресурсов или потоковом сервисе, аутентифицированном сетевом транспорте, матчмейкинге либо готовом координаторе rollback. Пути 2.5D и 3D остаются поэтапными возможностями: CPU-алгоритмы и дескрипторы не являются квалифицированным аппаратным графическим бэкендом.

## Распределение ответственности

HopeYouRise отвечает за ограниченное состояние мира, жизненный цикл сущностей, фиксированные такты, эталонный CPU-рендеринг и примитивы движка. Reaper отвечает за игровую политику, детерминированные правила, манифесты ресурсов/сборки и координацию соответствия. Хост предоставляет часы, ввод, сессию, окно, поверхность и службы устройств. Использующие движок игры владеют собственным контентом и балансом и остаются отдельными приложениями.

## Документация

- [Engine architecture and staged roadmap](docs/)
- [Editor project](src/editor/HyrEditor/HyrEditor.csproj)
- [Editor guide](src/editor/HyrEditor/README.md)
- [Reaper integration contracts](src/integrations/reaper/)
- [Source provenance](src/provenance/SOURCES.md)
- [License](LICENSE)

## Участие и лицензия

Contributions should preserve the separation between engine runtime, Reaper-owned game policy, host services and consuming-game content. See [LICENSE](LICENSE) and the provenance records in [provenance/SOURCES.md](src/provenance/SOURCES.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). HopeYouRise — переиспользуемый движок. Использующие его игры остаются отдельными проектами.</sub>
