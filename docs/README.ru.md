<div align="center">

# HopeYouRise — игровой движок и ограниченная среда выполнения на C17

**Повторно используемая основа для детерминированной симуляции, состояния мира, CPU-рендеринга и интеграции игр.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Core-C17-171717?style=for-the-badge" alt="Ядро C17" />
<img src="https://img.shields.io/badge/Simulation-deterministic-f0c94a?style=for-the-badge" alt="Детерминированная симуляция" />
<img src="https://img.shields.io/badge/Renderer-CPU%20reference-171717?style=for-the-badge" alt="Эталонный CPU-рендерер" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Четыре языка" />
</div>

HopeYouRise (HYR) — самостоятельный переиспользуемый проект игрового движка, а не отдельная игра. Его ограниченная среда выполнения на C17 предоставляет детерминированную симуляцию, управление сущностями, эталонный CPU-рендерер, запросы столкновений и контракты интеграции. Игры, использующие HYR, владеют своими персонажами, правилами, уровнями, авторскими ресурсами, кампаниями и балансом.

## Возможности текущей среды выполнения

- **Основа мира и сущностей:** хранилище мира, которым владеет вызывающий код, сущности с поколениями и ограниченная симуляция с фиксированным шагом Q16.16.
- **Детерминированное состояние:** стабильное хеширование состояния и предсказуемая генерация команд отрисовки.
- **Эталонный CPU-рендерер:** вывод ARGB8888, регистрация текстур и ограниченный импорт BMP.
- **Основы столкновений:** разрешение контактов 2D AABB и примитивы контактов/запросов 3D AABB.
- **Графические алгоритмы:** нативные CPU-алгоритмы 2D/3D и ограниченный каталог из 35 графических техник; это reference/CPU-путь, а не аппаратный GPU-рендерер.
- **Необязательная 3D-физика:** адаптер Jolt 5.6.0 за флагом `HYR_ENABLE_JOLT_PHYSICS`: static/kinematic/dynamic тела, box/sphere/capsule/convex hull, fixed/hinge joints, raycast и linear-cast CCD для динамических тел. По умолчанию адаптер выключен.
- **Анимация и сцены:** покадровые sprite clips и новый ограниченный Q16.16 property-motion evaluator с режимами Step/Linear/Smoothstep, сериализация сцен и история команд редактирования; полноценный редакторский timeline, сохранение motion clips и skeletal animation остаются этапами развития.
- **Основы rollback:** снимки и временная шкала ввода для детерминированного повторного воспроизведения.
- **Ввод:** слоты устройств с защитой по поколениям, ограниченные события, привязки действий, SOCD и распознавание QCF/QCB/DP/charge по тикам.
- **Симуляция файтинга:** окна ходов на данных, разделение hitbox/hurtbox/pushbox, clash/trade, guard, hitstop, stun, классы отмены и квитанции событий.
- **Utility AI:** кривые признаков, ограниченная оценка действий, допуск по cooldown, стабильная сортировка приоритетов и выбор с заданным seed.
- **Частицы и камеры:** ограниченные runtime-примитивы эффектов и представления.

## Чёткие границы возможностей

Текущая среда пока не заявляет квалифицированный аппаратный GPU-рендерер, полноценный универсальный 3D-редактор, полный animation timeline, 2D/3D skeletal animation, произвольный CCD, production character controllers, production-навигацию или завершённый 3D asset/render pipeline. При этом уже существует ограниченный необязательный адаптер Jolt 5.6.0: он предоставляет набор 3D rigid-body форм, fixed/hinge constraints, raycast и linear-cast CCD, но включается отдельно и требует отдельной сборки/проверки. Это не означает наличие произвольного CCD, всех типов production joints или межплатформенной детерминированности физики. CPU 2D/3D алгоритмы — эталонный путь, а не квалифицированный GPU backend. Аутентифицированный онлайн-транспорт, matchmaking и production rollback coordinator также пока не заявлены.

## Владение компонентами и интеграции

| Слой | Ответственность |
|---|---|
| Среда HopeYouRise | Мир, жизненный цикл сущностей, фиксированные тики и эталонный CPU-рендеринг |
| Reaper | Игровая политика, детерминированные правила, контракты команд и повторов |
| Интеграция с Duck | Явные провайдеры часов, ввода, сессий, окон, поверхностей и устройств |
| Игра-потребитель | Состав бойцов, уровни, правила боя, авторские ресурсы и баланс |
| HopeYouRise Studio | Редакторская оболочка C# / .NET 10 + Avalonia через версионированный C ABI |
| VentuSample | Музыкальные ресурсы, DSP и аудио-контент; без микшера или audio callback в HYR |

У изменяемого мира симуляции должен быть ровно один владелец. Игра может использовать HYR как runtime мира либо потреблять read-only проекцию представления HYR; эти режимы владения не должны конкурировать.

## Пример контента отдельной игры

<p align="center"><img src="games/potreby/assets/archive/potreby-arena-keyart.svg" alt="Potreby consumer-game arena artwork illustrating a game that can use HopeYouRise" width="100%" /></p>
<p align="center"><sub>Scalable vector artwork from the separate Potreby consumer-game integration under <code>games/potreby/</code>; it is not presented as HopeYouRise engine UI.</sub></p>

Векторная иллюстрация выше относится к отдельной игре Potreby в каталоге `games/potreby/`. Она показывает, как игра может владеть собственными визуальными ресурсами, используя движок; это не скриншот интерфейса движка и не утверждение, что эти ресурсы входят в общий runtime API.

## Настольный редактор

Подробная целевая архитектура 2D/2.5D/3D authoring, motion timeline, графического backend и этапов внедрения описана в [Visual Authoring & Motion Studio v1 (RU)](HYR_VISUAL_MOTION_STUDIO_V1.ru.md) и [английской версии](HYR_VISUAL_MOTION_STUDIO_V1.md). Начальный runtime evaluator ключевых кадров находится в `src/engine/hyr/include/hyr/hyr_motion.h` и `src/engine/hyr/src/motion.c`; он уже выполняет фиксированную арифметику Q16.16, но ещё не подключён к визуальному timeline.

HopeYouRise Studio — настольная оболочка на C# / .NET 10 + Avalonia, подключённая к среде C17 через версионированный ABI `hyr_editor_bridge`. Текущий набор инструментов включает иерархию мира, создание/удаление спрайтов, инспектор трансформаций Q16.16, undo/redo, fixed-step play/pause, CPU reference viewport и сохранение/загрузку сцен. Диалоги выбора файлов и потоки сцен принадлежат настольному хосту; нативная среда получает только ограниченные буферы.

Сборка нативной среды и editor bridge (CMake 3.16+ и компилятор C17):

```sh
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Сборка и запуск редактора:

```sh
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

Поместите платформенную библиотеку `hyr_editor_bridge` в каталог `native/` выходных файлов редактора либо задайте `HYR_NATIVE_LIBRARY`. Подробнее: [editor/HyrEditor/README.md](editor/HyrEditor/README.md).

## Сборка и тестирование

Автономная нативная цель не требует обязательных сторонних зависимостей. Из корня репозитория:

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Необязательные проверки чисел и геометрии на Zig 0.17.1:

```sh
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

## Карта репозитория

- `engine/hyr/` — автономная среда C17, версионированный ABI редактора, публичные заголовки и нативные тесты.
- `editor/HyrEditor/` — настольная редакторская оболочка C# / Avalonia.
- `engine/hyr/zig/` — необязательный модуль числовой и геометрической конформности Zig.
- `integrations/reaper/` — контракты и снимки исходников политик, принадлежащие Reaper.
- `docs/` — архитектура, зрелость, этапы развития, игровые профили, верификация и границы интеграции.
- `provenance/` — исходные пути, ревизии, лицензии и заметки о переносе.

## Происхождение и лицензирование

Импортированный исходный код HYR/Reaper распространяется по Apache-2.0; см. [LICENSE](LICENSE). Происхождение и история отдельных файлов зафиксированы в [provenance/SOURCES.md](provenance/SOURCES.md). Внешний код хостов с другими условиями повторного использования указан ссылками, а не скопирован без уведомления.

## Инженерное правило

Возможность считается реализованной только тогда, когда её код-владелец, контракт, поведение при сбое, тесты и свидетельства целевой сборки согласованы. Строка дорожной карты, дескриптор или открытая интеграция не доказывают наличие работающего нативного провайдера.

## Ведущий проекта

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Лицензия](LICENSE)
