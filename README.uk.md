<!-- HopeYouRise README · Українська · top-tier repository identity v1 -->
<div align="center">

# HopeYouRise — універсальний ігровий рушій на C17

**Детермінована симуляція, обмежені примітиви середовища виконання та переносна інтеграція ігор.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Runtime-C17-171717?style=for-the-badge" alt="C17 runtime" />
<img src="https://img.shields.io/badge/Simulation-Deterministic-d4af37?style=for-the-badge" alt="Deterministic simulation" />
<img src="https://img.shields.io/badge/Renderer-CPU%20reference-171717?style=for-the-badge" alt="CPU reference renderer" />
</div>

## Огляд

HopeYouRise (HYR) — окремий проєкт універсального ігрового рушія, який можна повторно використовувати, а не застосунок конкретної гри. Його обмежене середовище виконання на C17 надає детерміновану симуляцію, керування сутностями, еталонний рендерер CPU, запити зіткнень і контракти інтеграції. Ігри, що використовують HYR, самостійно визначають персонажів, правила, рівні, авторські ресурси, кампанії та баланс.

## Можливості середовища виконання

- Основа світу й сутностей: пам’ять світу, якою керує викликач, сутності з поколіннями та обмежена симуляція з фіксованим кроком Q16.16.
- Детермінований стан: стабільне хешування стану й передбачувана генерація команд малювання.
- Еталонний рендерер CPU: формат ARGB8888, реєстрація текстур і обмежений імпорт BMP.
- Основи зіткнень: реакція на контакти 2D AABB та примітиви контактів/запитів 3D AABB.
- Засоби візуалізації: нативні алгоритми CPU для 2D/3D і обмежений каталог із 35 графічних технік.
- Анімація та сцени: покадрова анімація спрайтів, серіалізація сцен та історія команд редагування.
- Примітиви rollback: знімки стану й основи часової шкали введення для детермінованого повторення.
- Підсистема введення: безпечні за поколіннями слоти пристроїв, обмежені події, прив’язки дій, SOCD та розпізнавання рухів за тактами.
- Симуляція файтингу: дані вікон рухів, розділення hitbox/hurtbox/pushbox, зіткнення й обміни, блок, hitstop, оглушення, класи скасування та квитанції подій.
- Utility AI, частинки й камери на основі обмежених примітивів середовища виконання.

## Модель інтеграції рушія

```text
Вміст і правила гри → ігрова політика та контракти інтеграції Reaper → середовище виконання HopeYouRise C17 → детермінована симуляція й еталонний рендеринг CPU → служби вікна, введення, годинника та пристроїв від хоста.
```

## Швидкий старт

Для окремого рушія потрібні CMake 3.16+ і компілятор із підтримкою C17. Редактор потребує .NET 10 і сумісного середовища Avalonia. Необов’язкова перевірка Zig використовує Zig 0.17.1. Для набору інтеграційних контрактів потрібен CLI/runtime Reaper.

## Збирання нативного середовища

Зберіть і перевірте окреме нативне середовище виконання:

```bash
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Настільний редактор

Зберіть і запустіть настільний редактор:

```bash
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

Бібліотека hyr_editor_bridge для відповідної платформи має бути доступна в каталозі native вихідних файлів редактора або вибрана через змінну середовища HYR_NATIVE_LIBRARY.

## Перевірка Reaper

```bash
reaper integrations/reaper/tests/portfolio_conformance.rpr
```

Optional Zig 0.17.1 numeric/geometry conformance:

```bash
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

## Межі та зрілість

Поточне середовище виконання не заявляє про повноцінний апаратний GPU-рендерер, універсальний редактор 3D-сцен, безперервне виявлення зіткнень довільних форм, шарніри, виробничу навігацію, повний конвеєр підготовки ресурсів або потокову службу, автентифікований мережевий транспорт, матчмейкінг чи готовий координатор rollback. Шляхи 2.5D і 3D залишаються поетапними можливостями: алгоритми CPU та дескриптори не є кваліфікованим апаратним графічним бекендом.

## Розподіл відповідальності

HopeYouRise відповідає за обмежений стан світу, життєвий цикл сутностей, фіксовані такти, еталонний рендеринг CPU та примітиви рушія. Reaper відповідає за ігрову політику, детерміновані правила, маніфести ресурсів/збирання й оркестрацію відповідності. Хост надає годинник, введення, сеанс, вікно, поверхню та служби пристроїв. Ігри-користувачі володіють власним вмістом і балансом та залишаються окремими застосунками.

## Документація

- [Engine architecture and staged roadmap](docs/)
- [Editor project](src/editor/HyrEditor/HyrEditor.csproj)
- [Editor guide](src/editor/HyrEditor/README.md)
- [Reaper integration contracts](src/integrations/reaper/)
- [Source provenance](src/provenance/SOURCES.md)
- [License](LICENSE)

## Участь і ліцензія

Contributions should preserve the separation between engine runtime, Reaper-owned game policy, host services and consuming-game content. See [LICENSE](LICENSE) and the provenance records in [provenance/SOURCES.md](src/provenance/SOURCES.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). HopeYouRise є універсальним рушієм. Ігри, що його використовують, залишаються окремими проєктами.</sub>
