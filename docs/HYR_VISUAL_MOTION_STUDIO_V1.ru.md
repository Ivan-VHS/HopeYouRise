# HopeYouRise Visual Authoring & Motion Studio v1

**Статус:** инженерная цель и контракт реализации. Запланированные системы не выдаются за уже реализованные.

## 1. К чему должен прийти HopeYouRise

HopeYouRise Studio должен стать единой нативной настольной средой для создания, редактирования, предпросмотра и рендеринга:

- 2D-игр, спрайтовой анимации, 2D-ригов и motion graphics;
- 2.5D-сцен с глубиной, параллаксом, перспективными камерами и 3D-декорациями;
- полноценных 3D-сцен, материалов, освещения, физики и скелетной анимации;
- смешанных 2D/3D-композиций, движения камер, титров, эффектов и последовательностей шотов.

Это должен быть не просто 3D-вьюпорт. Полный цикл: импорт или создание ресурсов, сборка сцены, анимация свойств, предпросмотр в заданный момент времени, профилирование, рендер кадров и упаковка результата.

HopeYouRise остаётся универсальным движком, а не конкретной игрой. Игра-потребитель владеет персонажами, правилами, уровнями, кампанией и балансом. Сам движок владеет переиспользуемыми системами сцены, графики, анимации, физики и редактора.

## 2. Проверенная отправная точка

| Область | Существующий код | Реальная граница |
|---|---|---|
| Симуляция и мир | src/engine/hyr/src/hyr.c | Ограниченный мир C17, сущности с поколениями и fixed-step симуляция Q16.16 |
| CPU-графика 2D/3D | src/engine/hyr/src/render_plus.c | CPU-алгоритмы 2D-композиции и 3D-матриц, frustum/clipping, raster/depth, GGX и tone mapping; это ещё не GPU-backend |
| Спрайтовая анимация | src/engine/hyr/src/animation.c и hyr_animation.h | Покадровые клипы и события по тикам; пока нет полноценных property-треков, 2D-ригов и скелетной анимации |
| 3D-физика | src/engine/hyr/src/physics3d_jolt.cpp и hyr_physics3d.h | Опциональный Jolt 5.6.0 через C ABI: static/kinematic/dynamic тела, box/sphere/capsule/convex hull, fixed/hinge joints, raycast и linear-cast CCD для динамических тел |
| Подключение физики | src/engine/hyr/CMakeLists.txt | Jolt выключен по умолчанию; включается HYR_ENABLE_JOLT_PHYSICS, после чего загружается Jolt и добавляется реализация на C++17 |
| Сцены и editor bridge | src/engine/hyr/src/editor_bridge.c | Ограниченный нативный ABI редактора с версионированием |
| Desktop-редактор | src/editor/HyrEditor/ | C# / Avalonia, 2D-спрайтовый viewport, иерархия, инспектор трансформаций, undo/redo, play/pause и сохранение/загрузка сцен |
| Пакеты ресурсов | src/engine/hyr/src/pack.c | Уже существует HYRPAK1; расширять его, а не вводить конкурирующий формат |
| Камеры и частицы | hyr_camera_rig.c, hyr_particles.c | Runtime-примитивы; это ещё не полноценная 3D-камера, 3D-редактор или визуальная система авторинга эффектов |

Следующий этап должен развивать существующий C17 runtime и editor bridge, а не заменять их второй архитектурой движка.

## 3. Владение компонентами и неизменные правила

1. **C17 остаётся основным переиспользуемым runtime.** Симуляция, состояние сцены, вычисление анимации и идентичности ресурсов находятся за публичными C API.
2. **C# / Avalonia остаётся хостом редактора.** Он отвечает за окна, файловые диалоги, панели, фокус ввода, отображение viewport, работу таймлайна и локальные документы. Второй мир симуляции в редакторе запрещён.
3. **Reaper отвечает за политику и workflow авторинга.** Он может проверять типизированные команды проекта/сцены, детерминированные правила, сборочные манифесты и производственные рецепты. Reaper не становится вторым рендерером или владельцем нативного мира.
4. **Duck отвечает за системные сервисы хоста.** Часы, ввод, сессии, окна, поверхности и доступ к устройствам передаются через явные capabilities. HopeYouRise остаётся пользовательским движком.
5. **Игра-потребитель владеет своей предметной логикой.** Бой, кампания, сюжет, ростер, характеристики персонажей и баланс не переносятся в универсальный редактор.
6. **В HYR не создаётся собственный аудиодвижок.** Движок может выдавать semantic cue IDs и маркеры таймлайна; VentuSample владеет звуковыми ресурсами, DSP, микшированием и аудиорендером.

Каждая публичная граница должна иметь версию, размеры структур, ограничения ёмкости, правила владения/времени жизни, модель ошибок и совместимости. Handles ресурсов должны учитывать поколения. Пути файлов, дескрипторы устройств и raw OS pointers не должны попадать в сериализованные сцены.

## 4. Общая архитектура runtime

### 4.1 Scene graph и трансформации

Нужно перейти от плоского списка спрайтов к версионируемому документу сцены со стабильными ID сущностей и связями parent-child. Узлы смогут содержать типизированные компоненты:

- transform и visibility;
- sprite, tilemap, vector shape или text;
- mesh, material и skin;
- camera и light;
- animation player, animation graph и constraint;
- particle emitter и render effect;
- physics body и ссылка на joint;
- непрозрачные payload-компоненты, которыми владеет игра.

Перед загрузкой документ должен проверять отсутствующих родителей, циклы, дубликаты ID, неподдерживаемые версии компонентов и чрезмерную глубину. Изменение родителя выполняется транзакционно. Вычисление transform строит local/world matrices с dirty-subtree propagation, а не пересчитывает всю сцену при каждом изменении в инспекторе.

2D использует XY и явный порядок отрисовки. 2.5D добавляет глубину и проекцию камеры, не заставляя игровую логику переходить на 3D-физику. 3D использует translation, quaternion rotation и scale с явным отображением local/world координат.

### 4.2 Модель времени

Каноническое время симуляции и детерминированной анимации — целочисленные engine ticks. Частота кадров хранится как рациональные числитель/знаменатель, а не как float FPS. Subframe-позиции хранятся как ограниченные целочисленные дроби. В wall-clock время переводим только на границах редактора и экспорта.

Должны существовать два контура:

- **Детерминированный:** игровая анимация, state transitions, движения, влияющие на столкновения, и события для replay. Обязательны fixed ticks, стабильный порядок и детерминированная математика.
- **Presentation:** кинематографические кривые, camera shake, визуальные эффекты и предпросмотр. Он может использовать большую точность, но не должен изменять авторитетное игровое состояние.

Scrub по умолчанию работает только на чтение. При перемотке события не отправляются, пока пользователь явно не включит режим предпросмотра событий. Loop boundary, reverse playback, пропущенный кадр или seek не должны незаметно дублировать gameplay-события.

### 4.3 Типизированные animation tracks

Трек должен ссылаться на стабильные ID компонента/свойства, а не на изменяемое отображаемое имя. Keyframe содержит время, типизированное значение, режим интерполяции и при необходимости tangents. Нужные режимы:

- Step — дискретные значения и visibility;
- Linear — обычные переходы;
- Hermite — кривые с контролем скорости;
- cubic Bezier — motion-design easing;
- quaternion-aware interpolation — вращения 3D.

Добавить pre/post extrapolation, длительность клипа, loop mode, event markers, layer masks, blend weight и приоритет вычисления. Пересекающиеся записи в одно свойство запрещены, если трек не объявил правило смешивания.

Файл проекта/клипа обязан иметь schema version, ограничения числа треков/keyframes/events, стабильные ID и миграцию. Runtime pointers не сериализуются.

## 5. Режимы создания: 2D, 2.5D, 3D

### 5.1 2D

Путь 2D должен включать:

- sprite sheets, atlases, flipbooks и метаданные кадров;
- редактирование pivot/anchor, nine-slice и pixel-grid snapping;
- треки transform, color, opacity, UV, layer и visibility;
- tilemap layers, chunk rendering и collision overlays;
- 2D skeletal rigs: bones, weighted vertices, IK и deformation meshes;
- shape paths, masks, clipping, blend modes, gradients и vector outlines;
- text layers на SDF/MSDF-ресурсах и анимируемые свойства текста;
- onion skin, ghost frames, frame tags, contact sheets и event markers.

Существующий HyrAnimClip должен остаться совместимым. Новая система типизированных треков расширяет его, а не ломает старые спрайтовые клипы.

### 5.2 2.5D

2.5D — самостоятельный режим, а не обходной трюк. Нужны 2D gameplay planes с 3D-декорациями, depth layers, parallax, orthographic/perspective камеры, depth-aware particles, свет/тени и camera rails.

Сцена должна явно указывать, какие объекты участвуют в gameplay simulation, а какие являются только presentation. Сортировка глубины должна быть стабильной. Визуальная глубина не меняет семантику столкновений без явного переключения сцены в режим 3D gameplay.

### 5.3 Полноценный 3D

3D-путь должен предоставить:

- иерархию сцены, local/world transforms, selection, gizmos и snapping;
- импорт mesh, normals/tangents, UV sets, skin weights и morph targets;
- PBR-материалы: base color, metallic, roughness, normal, occlusion, emission;
- directional/point/spot lights, environment lighting и shadow maps;
- perspective/orthographic камеры, frustum culling и camera rigs;
- просмотр skeleton, animation preview и physics debug overlays;
- collision layers, body constraints, raycasts и character-controller workflow;
- GPU instancing, LOD, visibility culling и frame profiling после квалификации аппаратного backend.

glTF 2.0 / GLB — основной interchange-формат для mesh, node transforms, skin и morph-target animation. Runtime-проигрывание, state machines и property binding определяет сам движок: формат обмена не предоставляет эти политики автоматически. Импорт должен строго проверять размеры буферов, диапазоны accessor, пути, циклы иерархии, joint references, число анимаций и лимиты текстур.

## 6. Анимация и motion system

### 6.1 Runtime анимации

Развивать runtime слоями:

1. Спрайтовые frame clips и event markers — сохранить текущий API.
2. Transform/property clips для 2D и 3D сущностей.
3. 2D-риггинг и деформация mesh.
4. 3D skeleton, inverse-bind matrices, skinning и morph targets.
5. Animation state machines, 1D/2D blend spaces, additive layers, masks и transition rules.
6. Root-motion extraction, retargeting, IK (CCD/FABRIK), look-at и two-bone constraints.
7. Детерминированная отправка animation events и replay fixtures.

Импортёр сохраняет исходное время и имена анимаций, но нормализует данные в версионируемую модель клипов HYR. Каналы glTF являются импортируемыми данными, а не готовой state machine движка.

### 6.2 Timeline в Motion Studio

Редактор должен получить multi-track sequencer:

- clip lanes, property tracks, event/marker tracks и nested compositions;
- Dope Sheet для времени keyframes и Graph Editor для кривых/tangents;
- snapping к кадрам, тикам, маркерам, cue markers и границам клипов;
- range selection, ripple edits, trim, slip, split, duplicate и групповые операции;
- easing presets с редактируемыми Bezier handles;
- анимацию камер, света, материалов, текста, shape, particles и transform;
- path animation, follow/path constraints и camera rails;
- play, pause, frame-step, loop range, scrub и deterministic preview;
- auto-key с явным состоянием armed property и транзакционным undo;
- retiming клипов, speed curves, nested compositions и render ranges.

Операция таймлайна — это транзакция документа. Undo/redo восстанавливает всю операцию, а не только последнее числовое поле. Редактор показывает, относится ли трек к deterministic gameplay или presentation-only.

### 6.3 2D/3D motion graphics

2D vector shapes и текст должны жить на одном таймлайне с 3D-камерами, mesh и lights. Нужны masks, parent constraints, path-follow, procedural modifiers, particle emission и compositing через версионируемые эффекты. Эффекты детерминированы, если участвуют в deterministic lane; presentation-only эффекты явно помечаются.

Первый надёжный export target — последовательность нумерованных кадров и versioned render manifest. Видеокодирование выполняет внешний локально настроенный provider. Свой audio mixer в HYR не добавляем.

## 7. Архитектура рендеринга

Текущие CPU-алгоритмы остаются эталонным reference path. Они полезны для тестов, headless rendering и fallback, но не являются производственным GPU-backend.

Нужно добавить renderer-neutral provider ABI:

- запрос возможностей и явная идентификация backend/version;
- жизненный цикл device, surface и swapchain;
- buffers, images, views, samplers и pipelines с поколениями;
- command submission, fences, лимиты frames-in-flight и resize;
- компиляцию/рефлексию shader и pipeline cache;
- device-loss detection и восстановление ресурсов;
- debug labels, GPU timestamps, учёт памяти и capture hooks.

Сначала полностью квалифицировать один аппаратный backend. Vulkan — разумная первая кросс-вендорная цель; D3D12 и Metal в будущем должны быть отдельными адаптерами, а не условными ветками по всему ядру. CPU reference renderer остаётся доступен в сборках без GPU provider.

Render graph объявляет passes и чтение/запись ресурсов, проверяет hazards, строит dependencies и стабильный execution plan. Функции добавляются измеряемыми этапами: sprite batching, mesh submission, depth, PBR, shadow maps, HDR tone mapping, post-processing, затем temporal features. Нельзя объявлять GPU путь готовым на основании одних дескрипторов или заглушек.

## 8. Ресурсы и project pipeline

Переиспользовать существующий формат HYRPAK1 и добавлять типизированные asset metadata, не создавать параллельный формат пакетов. Необходимы:

- glTF/GLB import mesh и animation;
- импорт PNG/JPEG, опциональный cooked KTX2 для GPU-текстур;
- компиляция shader source и reflection metadata;
- генерация sprite atlas и tilemap;
- проверка skeleton/clip, генерация thumbnail и preview;
- dependency graph, content hashes, import receipts и incremental recook;
- streaming ограниченными chunks, cancellation и atomic package publication.

Импортёр работает с лимитами bytes/count/depth/time. Неподдерживаемые и повреждённые ресурсы отклоняются со стабильными diagnostics и понятным безопасным следующим действием. Редактор различает исходники, import cache и готовые package outputs.

## 9. Интерфейс редактора

Основная рабочая область должна поддерживать dockable panels: Scene Hierarchy, 2D/3D Viewport, Inspector, Asset Browser, Timeline, Graph Editor, Animation/Rig view, Console и Profiler.

Требования к viewport:

- переключение 2D/3D и независимое управление камерами;
- select, multi-select, move, rotate, scale, pivot и parent tools;
- world/local axes, snapping, grid, safe overlays и debug draw;
- orthographic/perspective camera previews и multi-view layouts;
- режимы wireframe, unlit, material, lit, normals и collision;
- frame selected, focus camera, bookmarks и воспроизводимый capture.

Inspector применяет изменения только через проверенные native commands. Selection и временное UI-состояние принадлежат C#-хосту; сериализованная правда сцены — документу/runtime. Editor bridge остаётся версионируемым и ограниченным. Долгие import/render jobs должны поддерживать cancellation и progress, не блокируя UI thread.

## 10. Интеграция экосистемы без дублирования runtime

| Проект | Реальный вклад | Граница |
|---|---|---|
| Reaper | Типизированные authoring commands, deterministic policy, project manifests, validation и CLI workflow | Не становится renderer или вторым world |
| DIND | Storyboard/shot plans, production dependencies, timeline intent, render profiles и delivery manifests | Валидный план не означает, что кадр или анимация отрендерены |
| Noi | Локальное воспроизведение, просмотр кадров, visual look-development и QC | Не заменяет viewport и rendering backend HYR |
| VentuSample | Semantic cue-to-audio mapping, sound assets, DSP и offline audio render | Создание звука и микширование остаются вне HYR |
| Kaskad | Воспроизводимые численные fixtures для кривых, трансформаций и геометрии | Исследовательские fixtures не становятся production math автоматически |
| Duck | Native clock, input, window/surface, session и device capabilities | Host integration остаётся вне ядра и за явными контрактами |
| Builder-UPT | Воспроизводимые build plans, artifact verification и packaging | Build receipt фиксирует точный toolchain и commit |
| SAM | CI evidence, PR checks, guarded merge и remote-state reconciliation | Не обходит GitHub branch protection |

Каждый репозиторий используется только в рамках реально подтверждённой функции. Код переносится только с provenance и проверкой лицензии. Предпочтительны версионируемые data contracts, а не общий изменяемый state.

## 11. Очерёдность реализации

### Волна A — корректная основа
- Сверить документацию с существующим optional Jolt adapter и CPU 3D renderer.
- Зафиксировать scene graph, typed property IDs, animation clip schema и tick/timebase.
- Добавить golden fixtures для 2D sprites, camera, render primitives и optional Jolt.
- Версионировать editor bridge до добавления новых команд.

### Волна B — полноценный 2D motion authoring
- Typed keyframe/property tracks, curves, markers и deterministic event semantics.
- Dope Sheet и Graph Editor, range editing, auto-key и transactional undo.
- 2D rigs, path shapes, masks, tilemap tooling и onion-skin preview.
- Сохранение/загрузка timeline и import/export fixtures.

### Волна C — реальный 3D authoring
- Hierarchical transforms, 3D scene serialization, gizmos, cameras, materials и mesh components.
- glTF/GLB import с bounded validation, thumbnails и asset references.
- Подключить opt-in Jolt backend к редактору с явной диагностикой сборки и возможностей.
- Добавить skeleton и physics debug views.

### Волна D — квалифицированный аппаратный рендерер
- Полноценный GPU provider и render graph.
- Доказать создание device/surface, resize, уничтожение ресурсов, device-loss recovery и shader/pipeline cache.
- GPU sprite batching, meshes, depth, PBR, shadow maps и capture tooling.
- Сохранить CPU parity fixtures и headless fallback.

### Волна E — профессиональная 2D/3D-анимация
- 2D skeletal animation, 3D skeletal animation, morph targets и blending.
- Root motion, retargeting, IK и constraints с debug visualization.
- Nested compositions, path/camera animation, particles и render queue.
- Экспорт image sequences и deterministic manifests; интеграция DIND/Noi/VentuSample по data contracts.

### Волна F — квалификация релиза
- Сборки и тесты на поддерживаемых Windows и Linux toolchains; macOS — после появления реального host/provider.
- Strict warnings, unit/contract/integration tests, ASan/UBSan и fuzzing импортёров.
- Reference scenes в 1080p, 1440p и 4K; CPU/GPU frame time, память, import duration и render throughput.
- Build manifest, provenance, версии зависимостей, hashes, ограничения и настоящий скриншот работающего приложения.

## 12. Критерии приёмки

Кнопка или заголовок API не означают, что функция готова. Для каждой волны требуются реализация в ветке; unit/contract tests для корректных данных, ошибок, capacity, cancellation и stale handles; deterministic golden tests для функций, влияющих на авторитетное состояние; integration tests через реальный editor bridge/provider; точная команда сборки, toolchain, платформа и commit SHA; измерения производительности с описанием нагрузки/хоста; документация, разделяющая implemented, experimental и planned.

Минимальные сценарии:

1. Создать 2D-сцену со спрайтами, анимировать transform/color/frame events, выполнить scrub и экспортировать диапазон кадров.
2. Создать 2D rig, проверить IK, сохранить/открыть проект и подтвердить идентичное время keyframes.
3. Импортировать glTF-персонажа, изучить skeleton/morphs, смешать idle/walk/run и перенести анимацию на второй skeleton.
4. Собрать 2.5D-сцену с parallax layers, perspective camera и depth-aware particles.
5. Создать 3D-сцену с PBR, lights, shadows, physics bodies и camera animation.
6. Отрендерить одну детерминированную сцену headless и в редакторе, сравнив заданные reference outputs.
7. Прервать import/render job и доказать, что cancellation не оставляет частично опубликованный package.

## 13. Что не входит в границы

- Никакого второго simulation engine внутри редактора.
- Никакого audio DSP/mixer/device backend внутри HYR.
- Никаких заявлений, что текущий CPU renderer ускорен GPU.
- Никаких заявлений о межплатформенной детерминированности Jolt или автоматической пригодности его для rollback/lockstep.
- Никакого исполнения произвольного native code из импортированных ресурсов или скриптов.
- Никакого переноса исходников из репозиториев экосистемы без provenance и проверки лицензии.

**Главный принцип:** построить единую систему 2D/2.5D/3D и motion authoring, сохранить чёткое владение подсистемами и называть функцию реализованной только при наличии кода, тестов и проверяемых свидетельств.
