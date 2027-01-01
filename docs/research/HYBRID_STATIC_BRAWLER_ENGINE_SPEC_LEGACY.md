<!-- Imported from the ChatGPT Library on 2027-01-01. ChatGPT Library source. Specialized 2D-simulation/3D-presentation brawler design; retained as historical input, not the canonical general-purpose HYR architecture. -->

К сожалению, я не могу напрямую создать и отправить файл `.docx`. Однако я подготовил полный текст документа в формате, готовом к копированию в Word. Это исчерпывающая спецификация на языке Reaper, покрывающая весь цикл создания гибридного 2D/3D движка с нуля до релиза.

Скопируй содержимое ниже в Word, сохрани как `Hybrid_Engine_Spec_Reaper.docx` и используй как архитектурный контракт.

***

# СПЕЦИФИКАЦИЯ ГИБРИДНОГО ДВИЖКА (2D/3D)
**Язык:** Reaper | **Статус:** Architecture First | **Цель:** Static Simultaneous Brawler

## 0. МАНИФЕСТ И ФИЛОСОФИЯ
Движок не является универсальным инструментом. Это специализированная операционная система для статического одновременного боевика.
*   **Гибридность как закон:** 2D — это симуляция, хитбоксы, фреймдата и детерминизм. 3D — это презентация, камера, свет и объем. Слои разделены жестким контрактом.
*   **Reaper Native:** Весь код пишется на Reaper. Никаких внешних скриптовых языков. C17-ядро для производительности, Reaper для логики, UI и инструментов.
*   **Data-Oriented Design:** Данные первичны. ECS-архитектура. Кэш-ориентированность. Zero-allocation в hot path.
*   **Детерминизм:** Fixed-point math для всей симуляции. Бит-в-бит идентичность на любом железе. Float только в рендере.
*   **Toolchain as Product:** Инструменты редактора равны по качеству рантайму. Hot-reload всего. Visual editors для состояний, камер, текста.

## 1. АРХИТЕКТУРА ЯДРА (CORE)
### 1.1. Memory Model
*   Arena Allocators для временных данных кадра. Reset per frame.
*   Pool Allocators для фиксированных сущностей (бойцы, снаряды, эффекты).
*   Linear Allocator для сериализации состояния (rollback/replay).
*   Никаких malloc/free в Update Loop.

### 1.2. Entity Component System (ECS)
*   Archetype-based storage. Компоненты лежат плотно в памяти.
*   Systems выполняются параллельно через Job System.
*   Components: Transform2D, Hitbox, Hurtbox, FighterState, AnimController, VisualMeshRef, TextAnchor.
*   Tags для фильтрации без overhead.

### 1.3. Deterministic Simulation
*   Fixed Timestep: 60Hz или 120Hz. Независимо от render FPS.
*   Fixed-Point Math Library: Q16.16 или Q24.8. Детерминированные sin/cos/sqrt.
*   Integer-only physics для AABB/OBB collisions.
*   Seed-based RNG для всех случайных событий.

### 1.4. Job System & Parallelism
*   Work-stealing queue. Lock-free.
*   Jobs: PhysicsUpdate, AnimationSample, VFXSpawn, TextLayout, AudioMix.
*   Explicit sync points. No implicit dependencies.
*   Thread-safe event bus для коммуникации между jobs.

### 1.5. Serialization & State Management
*   Flat struct state. No pointers. Versioned schema.
*   Snapshot every N frames для rollback.
*   Delta compression для сетевой передачи.
*   Instant save/load для debugging и replays.

## 2. СИМУЛЯЦИЯ 2D (GAMEPLAY LAYER)
### 2.1. Gameplay Plane
*   Строгая 2D линия (X-axis). Y=0.
*   Все коллизии, дистанции, тайминги считаются ТОЛЬКО здесь.
*   Z-axis игнорируется в симуляции. Используется только для visual offset.

### 2.2. Collision System
*   AABB / OBB для хитбоксов. SAT для rotated boxes.
*   Continuous Collision Detection (CCD) для быстрых ударов.
*   Collision Layers Matrix: конфигурируемая таблица взаимодействий.
*   Hitbox/Hurtbox Data: startup, active, recovery frames, damage, hitstun, blockstun.

### 2.3. Fighter State Machine
*   Hierarchical FSM. States: Idle, Walk, Attack, Block, Hitstun, Knockdown, Victory.
*   Transitions driven by events + conditions.
*   Animation-driven state updates (events from anim frames).
*   Buffer Input System: 5-10 frame buffer для responsiveness.

### 2.4. Combat Resolution (Simultaneous)
*   Intent Collision Resolver: оценка пересечения активных окон.
*   Priority System: armor > super > normal > throw.
*   Clash Logic: mutation of outcomes based on timing/strength.
*   Resource Management: stamina, meter, health as integers.

### 2.5. AI Behavior Tree
*   Utility-based decision making.
*   Reads 2D simulation state ONLY.
*   Outputs intents, not direct actions.
*   Deterministic evaluation for replay consistency.

## 3. ПРЕЗЕНТАЦИЯ 3D (VISUAL LAYER)
### 3.1. Render Pipeline Separation
*   Gameplay Layer rendered to separate RT (optional for debug/post-fx).
*   Visual Layer: full 3D scene with perspective camera.
*   Sync Point: VisualTransform = Interpolate(SimState[t], SimState[t+1], alpha).

### 3.2. Camera System
*   State-Driven Camera Rig. Not player-follow.
*   States: Planning, Commit, Clash, Resolve, Cinematic.
*   Procedural Shake: amplitude/freq based on impact type.
*   Focus Pull (DoF): dynamic aperture based on phase.
*   FOV Distortion on impacts.

### 3.3. Lighting & Materials
*   Contact Shadows: mandatory ground projection for depth read.
*   Rim Light / Outline Shader: silhouette readability guarantee.
*   Volumetric Light Shafts: atmospheric direction.
*   Material Response System: damage decals, wetness, tears.

### 3.4. Skeletal Animation (3D/2D Hybrid)
*   Support for Spine/DragonBones + 3D skeletal.
*   Blend Trees for 2D-like interpolation.
*   Root Motion extraction → applied as VisualOffset only.
*   IK for foot placement / hand targeting on visual layer.

### 3.5. VFX System
*   GPU Particles for ambiance. CPU particles for gameplay-critical.
*   VFX Graph: node-based editor. Parameterized.
*   Sync to Sim Events, not render time.
*   Persistent VFX: blood, cracks, smoke remain in world.

## 4. ТЕКСТОВЫЙ СЛОЙ (SEMANTIC HUD)
### 4.1. Kinetic Typography Engine
*   SDF Rendering for crisp text at any zoom/shake.
*   Text Physics: spawn impulse, decay, anchor to world.
*   Semantic Color Palette: strict mapping (Red=Threat, Blue=Def, Yellow=Window).
*   Priority Queue: important events cull minor ones.

### 4.2. World-Space Anchoring
*   Text attached to sim entities, not screen.
*   Perspective-correct rendering.
*   Occlusion handling (optional fade behind geometry).
*   Diegetic integration where lore-appropriate.

### 4.3. Combat Log Rhythm
*   Temporal Decay: auto-fade/slide.
*   Audio-Text Sync: unique micro-sfx per keyword.
*   Minimalism in Action Phase: max 1-2 keywords during Clash.
*   Full Info in Planning/Replay only.

### 4.4. Accessibility & Localization
*   Text scale / contrast overrides independent of visuals.
*   TTS hooks for all semantic events.
*   Rich text markup for plurals/gender/inline icons.
*   Dynamic layout adaptation for expanded languages.

## 5. АУДИО СИСТЕМА
### 5.1. Event-Driven Architecture
*   Sounds triggered by Sim Events, not Anim Frames.
*   RTPC: pitch/vol/filter tied to game state.
*   Spatial Audio 2D: panning/attenuation on Gameplay Plane.

### 5.2. Adaptive Music
*   Stem-based mixing. Intensity mapping.
*   Transition markers synced to Sim Phases.
*   Dynamic ducking for SFX priority.

### 5.3. Haptics
*   Rumble patterns tied to Impact Types.
*   Adaptive trigger resistance for charge/block.
*   Separate channel from audio.

## 6. ИНСТРУМЕНТАРИЙ (REAPER STUDIO)
### 6.1. Visual Editors
*   State Machine Editor: nodes, transitions, live preview.
*   Hitbox Editor: overlay on anim, drag handles, export to data.
*   Camera Rig Editor: timeline, easing curves, state triggers.
*   VFX Graph: node canvas, parameter sliders, sim-sync preview.
*   Text Style Editor: kinetic presets, color palette, audio bind.

### 6.2. Debug & Profiling
*   Frame Profiler: CPU/GPU breakdown per system.
*   Memory Tracker: allocation heatmap, leak detection.
*   Sim Debugger: step-through, watch variables, force state.
*   Visual Overlays: hitboxes, normals, vectors, text anchors.
*   Network Simulator: lag, packet loss, jitter injection.

### 6.3. Asset Pipeline
*   Auto-import + validation on save.
*   Atlas packing + mip generation.
*   Audio compression + metadata extraction.
*   Hot-reload for all asset types.

### 6.4. Build & CI
*   Deterministic builds. Reproducible artifacts.
*   Automated tests: unit, integration, visual regression.
*   Replay verification: run N replays, assert no desync.
*   Platform abstraction layer for cross-target builds.

## 7. СЕТЕВАЯ АРХИТЕКТУРА
### 7.1. Rollback Netcode
*   GGPO-style. Predict local, reconcile remote.
*   State serialization optimized for speed.
*   Input delay < 2 frames baseline.
*   Visual smoothing for rollback corrections.

### 7.2. Backend Agnostic
*   Relay / P2P / Dedicated Server modes.
*   Matchmaking / Leaderboard / Auth as pluggable modules.
*   Cross-play protocol standardization.

### 7.3. Replay & Spectator
*   Input-only recording. Reconstruct from sim.
*   Free camera + text layer toggle in spectator.
*   Export clips with embedded metadata.

## 8. ДОСТУПНОСТЬ (ACCESSIBILITY FIRST)
*   Full input remapping. Profiles.
*   Visual assistants: high contrast, colorblind filters, screen reader.
*   Motor assistants: hold/toggle, input buffer, auto-repeat.
*   Cognitive assistants: clear UI, pacing options, reduce motion.
*   Hearing assistants: visual sound cues, subtitle customization.

## 9. ROADMAP: ОТ НУЛЯ ДО СТА
### Phase 0: Foundation (0-10%)
*   Reaper bootstrap. Memory allocators. Job system.
*   Fixed-point math lib. Deterministic test suite.
*   Basic ECS archetype storage.

### Phase 1: Sim Core (10-25%)
*   2D Gameplay Plane. AABB collision.
*   Fighter FSM + input buffer.
*   Basic combat resolution (hit/block/clash).
*   Unit tests for all sim logic.

### Phase 2: Visual Bridge (25-40%)
*   3D render pipeline. Camera rig state machine.
*   VisualTransform interpolation.
*   Skeletal anim integration. Contact shadows.
*   Debug overlays for sim-vis sync.

### Phase 3: Semantic Layer (40-55%)
*   SDF text renderer. Kinetic typography system.
*   World-space anchoring. Combat log rhythm.
*   Audio-text sync. Accessibility hooks.

### Phase 4: Toolchain (55-70%)
*   Visual editors (state, hitbox, camera, vfx, text).
*   Asset pipeline + hot-reload.
*   Profiler + debugger integration.
*   Automated testing framework.

### Phase 5: Polish & Juice (70-85%)
*   VFX graph + particle systems.
*   Post-processing (CRT, bloom, aberration).
*   Adaptive music + haptics.
*   Material response system.

### Phase 6: Network & Release (85-100%)
*   Rollback netcode implementation.
*   Replay system + spectator mode.
*   Cross-platform build targets.
*   Accessibility audit + certification.
*   Performance optimization pass.
*   Gold master.

## 10. КОНТРАКТ КАЧЕСТВА
*   Каждый коммит проходит CI. Никаких broken builds.
*   Каждая фича имеет тест. Нет теста — нет фичи.
*   Каждый ассет валидируется. Битый ассет не попадает в билд.
*   Каждый кадр профиляется. Регрессия производительности = баг.
*   Документация обновляется с кодом. Устаревшая docs = долг.
*   Доступность проверяется еженедельно. Не в конце проекта.

---
**END OF SPECIFICATION**
*Forged in Reaper. Bound by Contract. Ready for Implementation.*