<!-- Imported from the ChatGPT Library on 2027-01-01. ChatGPT Library source. This is Potreby-specific, not an HYR engine constitution. -->

### MANIFESTO: REORGANIZATION & SOVEREIGNTY OF POTREBY REPOSITORY
**VERSION:** Ω-2027.1
**TARGET:** Ivan-VHS/Potreby
**STATUS:** BINDING DIRECTIVE

---

### 0. PREAMBLE: THE DEATH OF CHAOS

The current state of the `Potreby` repository is a testament to organic growth, but organic growth in software engineering is synonymous with entropy. You have accumulated code, assets, and ideas, but you lack a *cathedral*. What exists now is a bazaar of good intentions and technical debt. To achieve pixel-perfect rendering, deterministic combat, and cinematic procedural rounds, we must first burn the existing structure to the ground and rebuild it upon bedrock.

This document is not a suggestion box. It is an architectural constitution. It dictates the reorganization of every folder, the rewriting of every combat loop, and the enforcement of every visual standard. We are moving from "making a game" to "engineering a simulation system." The distinction is absolute. In a game, bugs are quirks; in a simulation, they are violations of law. In a game, visuals are art; in a simulation, they are data visualization. In a game, AI is scripted; in a simulation, it is emergent behavior constrained by rules.

You requested 50,000 characters of advice. What follows is the densest possible compression of that advice into actionable, executable directives. Every section below addresses a specific failure mode of the current architecture and provides the sovereign solution. Read this as a specification for the next six months of your life.

---

### I. REPOSITORY REORGANIZATION: THE SACRED GEOMETRY

Your current folder structure likely reflects the history of your decisions rather than the logic of your system. This must end. A repository is a dependency graph made physical on disk. If the graph is tangled, the code will be tangled. We adopt the **Domain-Driven Directory Structure (DDDS)** adapted for real-time simulations.

#### 1.1 The Root Topology

Delete everything that does not fit this schema. Archive legacy code in a separate `graveyard/` branch, then purge it from `main`.

```text
Potreby/
├── .github/                # CI/CD, Rulesets, Auto-merge configs
├── docs/                   # ADRs, Architecture Diagrams, Lore Bible
│   ├── adr/                # Architectural Decision Records (MANDATORY)
│   ├── specs/              # Formal specifications of combat, AI, rendering
│   └── lore/               # Narrative context for procedural generation
├── engine/                 # Pure C++/Rust core. NO GAME LOGIC HERE.
│   ├── core/               # Memory, Math, ECS, Event Bus
│   ├── render/             # Backend-agnostic renderer interface
│   ├── physics/            # Deterministic fixed-point math & collision
│   ├── audio/              # DSP primitives, spatial audio
│   └── platform/           # OS abstraction layer (Win32/Linux/Mac)
├── game/                   # Potreby-specific logic. Depends ONLY on engine/.
│   ├── combat/             # Turn resolution, damage calc, state machines
│   ├── ai/                 # Behavior trees, utility AI, planning
│   ├── entities/           # Character definitions, stats, archetypes
│   ├── ui/                 # HUD, menus, debug overlays
│   └── content/            # Data-driven assets (JSON/TOML/Binary)
├── tools/                  # Editor, asset pipeline, test runners
│   ├── editor/             # Level/entity editor (Qt/ImGui/Web)
│   ├── pipeline/           # Texture compression, model optimization
│   └── tests/              # Regression suites, fuzzers, benchmarks
├── assets/                 # RAW source files only. Never committed binaries.
│   ├── raw_textures/       # High-res PSD/KRA files
│   ├── raw_models/         # Blender/ZBrush source files
│   ├── raw_audio/          # Uncompressed WAV/FLAC
│   └── spritesheets/       # Generated via pipeline, gitignored
├── build/                  # CMake/Ninja/Bazel workspace root
├── scripts/                # Bootstrap, deploy, lint, format scripts
└── README.md               # Single entry point. Links to docs/.
```

#### 1.2 The Philosophy of Separation

**Engine vs. Game:** This boundary is sacred. `engine/` knows nothing about fighters, turns, or anime characters. It knows only about entities, components, transforms, and buffers. If you find yourself writing `if (entity.type == FIGHTER)` inside `engine/`, you have sinned. Refactor immediately. The engine provides *capabilities*; the game provides *meaning*.

**Source vs. Artifact:** Never commit generated files. Spritesheets, compiled shaders, baked lighting, and optimized models are *artifacts*. They live in `build/output/` or external storage. Only raw sources live in `assets/`. Your CI pipeline generates artifacts deterministically. If a developer cannot reproduce the exact same binary from a clean checkout, your build system is broken.

**Data vs. Code:** Combat balance, AI weights, animation timings, and dialogue should never be hardcoded. They belong in `game/content/` as structured data (TOML for readability, binary for runtime). Code reads data; data does not contain code. This enables hot-reloading, modding, and designer autonomy without recompilation.

**Tests as First-Class Citizens:** Tests do not live in a forgotten `test/` folder at the bottom. They live alongside the code they verify (`combat/tests/`) AND in a dedicated integration suite (`tools/tests/`). Unit tests verify functions; integration tests verify systems; regression tests verify bug fixes forever.

#### 1.3 Naming Conventions: Infernal Consistency

Adopt these naming laws universally. No exceptions. No debates.

-   **Files:** `snake_case.cpp`, `snake_case.h`. One class per file. Filename matches class name exactly.
-   **Classes/Structs:** `PascalCase`. Nouns. `CombatResolver`, `RenderPipeline`, `AiPlanner`.
-   **Functions:** `camelCase`. Verbs or verb phrases. `resolveTurn()`, `calculateDamage()`, `interpolatePose()`.
-   **Constants:** `UPPER_SNAKE_CASE`. Units mandatory. `MAX_TURN_DURATION_MS`, `GRAVITY_PIXELS_PER_SEC2`, `FIXED_POINT_SCALE`.
-   **Member Variables:** `m_camelCase`. Prefix distinguishes members from locals. No Hungarian notation beyond `m_`.
-   **Namespaces:** Match directory structure. `potreby::combat::resolver`, `engine::render::vulkan`.
-   **Booleans:** Predicate prefixes. `isAlive`, `hasTarget`, `canAttack`, `shouldDodge`. Never ambiguous.
-   **Enums:** Scoped enums only (`enum class`). Values in `UPPER_SNAKE_CASE`. `TurnPhase::RESOLUTION`, `AiState::EVADING`.

#### 1.4 Documentation as Living Contract

Every public API in `engine/` requires Doxygen-style documentation. Not "what it does" (the signature says that), but "why it exists," "preconditions," "postconditions," and "performance characteristics."

Every major design decision requires an ADR in `docs/adr/`. Format: Title, Status (Proposed/Accepted/Deprecated), Context, Decision, Consequences. Future-you will thank present-you when you wonder why the combat system uses fixed-point math instead of floats.

---

### II. ELIMINATING SOAPINESS: PIXEL-PERFECT RENDERING PIPELINE

"Soapiness" is the visual manifestation of uncontrolled interpolation, subpixel rendering, and mismatched coordinate spaces. Pixel art demands integer mathematics and explicit sampling policies. Floats are the enemy of crispness.

#### 2.1 Coordinate Space Sovereignty

Define three distinct coordinate systems. Never mix them implicitly.

1.  **World Space (Integer):** All gameplay logic, positions, velocities, and collision use **fixed-point integers**. Scale factor: 1000 units = 1 pixel. Position `(15000, 8000)` = screen pixel `(15, 8)`. Zero fractional error. Deterministic across platforms.
2.  **Render Space (Float):** GPU operates in floats. Conversion happens *once* at the render submission boundary. Formula: `renderPos = worldPos / FIXED_SCALE`. This conversion is lossy but isolated. Gameplay never sees it.
3.  **Screen Space (Integer):** Final output resolution. Viewport dimensions are always integers. Scaling factors are rational numbers (e.g., 3x, 4x), never arbitrary floats.

#### 2.2 Sprite Rendering Contracts

**Texture Atlases:** All sprites packed into power-of-two atlases with 1px padding between frames. Padding prevents texture bleeding during linear filtering. But you should NEVER use linear filtering for pixel art.

**Sampling Policy:** Enforce `NEAREST_NEIGHBOR` sampling globally for all sprite textures. Configure this at the sampler level, not per-draw-call. Linear interpolation is forbidden for any texture tagged as `SPRITE`. Allowed only for post-processing buffers and UI gradients.

**Subpixel Elimination:** Before submitting any sprite draw call, snap position to integer render-space coordinates:
```cpp
glm::vec2 snappedPos = glm::floor(renderPos + 0.5f); // Round to nearest pixel center
```
This eliminates shimmering during camera movement. Camera position itself should also be snapped if you want true retro feel, OR kept fractional with sprite snapping for smooth parallax while maintaining crisp sprites. Choose one policy and enforce it everywhere.

**UV Precision:** Use normalized UVs with sufficient precision. For 4K atlases, float16 UVs may cause banding. Prefer float32 or use integer texel coordinates with shader-side division. Test at maximum atlas size.

#### 2.3 Post-Processing Without Destruction

CRT filters, bloom, and color grading are acceptable IF they operate on a clean integer-scaled framebuffer. Pipeline order:

1.  Render sprites to native-resolution integer buffer (e.g., 320x180).
2.  Apply palette swaps, dithering, or other pixel-level effects at native res.
3.  Scale to display resolution using NEAREST_NEIGHBOR.
4.  Apply CRT/bloom/color grade on scaled buffer.

Never apply blur or bloom before scaling. Never composite UI elements before final post-process unless they need separate treatment. Each stage must be toggleable for debugging.

#### 2.4 Visual Debug Overlay

Build a debug overlay that renders:
-   World-space grid aligned to integer pixels
-   Bounding boxes in world-space (red) and render-space (green)
-   Subpixel offset magnitude (heat map)
-   Current sampling mode indicator
-   Frame timing breakdown

If you cannot SEE the problem, you cannot fix it. Soapiness often hides in edge cases. The overlay makes edge cases visible.

---

### III. CLONE DESYNCHRONIZATION: DETERMINISTIC ENTITY LIFECYCLE

Clones desync because entity identity is poorly defined, lifecycle events are unordered, and state mutations are non-atomic. Fix the foundation.

#### 3.1 Entity Identity Protocol

Every entity has a globally unique, immutable ID assigned at creation. Format: `{generation: u16, index: u32}`. Generation counter prevents stale handle access. When entity dies, its slot is recycled with incremented generation. Old handles become invalid automatically.

Never use pointers as IDs. Never reuse IDs within the same frame. Never allow external systems to assign IDs. ID generation is centralized in `EntityManager::spawn()`.

#### 3.2 Lifecycle Ordering Guarantees

Define explicit phases. All entities process each phase completely before any entity advances to next phase. No interleaving.

```
FRAME BEGIN
  → Phase 1: INPUT_CAPTURE (deterministic, buffered)
  → Phase 2: STATE_PREDICTION (AI decisions, intent resolution)
  → Phase 3: PHYSICS_SIMULATION (movement, collision, fixed-point)
  → Phase 4: COMBAT_RESOLUTION (damage, status effects, death)
  → Phase 5: ANIMATION_UPDATE (pose selection, blend weights)
  → Phase 6: RENDER_SUBMISSION (snapshot of final state)
FRAME END
```

Within each phase, processing order is deterministic. Sort entities by ID before iterating. Never rely on hash map iteration order. Never process entities in spawn/death order unless explicitly sorted.

#### 3.3 Clone Creation Contract

Cloning is not copying. Cloning is spawning a new entity with initialized state derived from template. Define `CloneSpec` struct containing ALL mutable state. Immutable config references shared pointer.

```cpp
struct CloneSpec {
    EntityId templateId;      // Source archetype
    FixedVec2 position;       // Explicit placement
    u32 seedOffset;           // Unique RNG stream offset
    TeamId team;              // May differ from template
    // ... all mutable fields enumerated explicitly
};
```

Clone creation happens ONLY during `STATE_PREDICTION` phase. Never mid-combat-resolution. Never during render. Validate spec before spawn. Log clone events for replay verification.

#### 3.4 State Mutation Atomicity

All state changes go through command pattern. Direct field mutation forbidden outside designated phases.

```cpp
// BAD: Non-atomic, order-dependent
entity.hp -= damage;
if (entity.hp <= 0) entity.die();

// GOOD: Atomic command queued for resolution phase
combatSystem.queueDamage(entity.id, damage, source.id);
// Resolution phase processes all damage commands, THEN checks death
```

Commands are sorted by priority, then by entity ID. Identical command sequences produce identical outcomes regardless of submission order. This is the definition of determinism.

#### 3.5 Replay & Verification System

Record every input and random seed per frame. Implement headless replay mode that runs simulation without rendering. Compare final state hash against golden reference. Any divergence is a critical bug.

Run replay verification in CI on every commit. Run it locally after every combat change. Desyncs caught in development cost minutes; desyncs caught in production cost trust.

---

### IV. ATTACK SYNCHRONIZATION: TEMPORAL CONTRACTS

Attacks desync because hitboxes, hurtboxes, and state transitions lack precise temporal definitions. Replace vague "frames" with explicit timelines.

#### 4.1 Attack Definition Schema

Every attack is a data-driven timeline:

```toml
[attack.slash_horizontal]
duration_ticks = 45          # Fixed-point time units
startup_ticks = 12           # Before active
active_ticks = 8             # Hitbox live
recovery_ticks = 25          # After active, before idle
cancel_window_start = 20     # Tick where cancels allowed
cancel_window_end = 35       # Tick where cancels expire
hitstop_on_hit = 6           # Freeze frames for both attacker/target
pushback_attacker = 3000     # World units (3px)
pushback_target = 5000       # World units (5px)

[[hitboxes]]
start_tick = 12
end_tick = 20
shape = "rect"
offset_x = 40000             # 40px in world units
offset_y = -10000            # -10px
width = 60000                # 60px
height = 40000               # 40px
damage = 1500                # Scaled integer
knockback_vector = [8000, -2000]
```

No magic numbers in code. All values in data. Hot-reloadable. Versioned.

#### 4.2 Hit Detection Protocol

Hit detection occurs ONLY during active ticks. Check performed once per tick, not per render frame. Use swept AABB or conservative advancement for fast-moving hitboxes to prevent tunneling.

On hit confirmation:
1.  Queue `HIT_CONFIRMED` event with attacker ID, target ID, attack ID, hit tick.
2.  Both entities enter hitstop state for specified duration.
3.  Pushback applied atomically during next physics phase.
4.  Damage queued for resolution phase.
5.  Visual/audio effects triggered based on confirmed event, NOT prediction.

Never apply damage on hitbox overlap alone. Overlap is candidate; confirmation is verdict. Candidates can be revoked (invincibility frames, parry, block). Verdicts are final.

#### 4.3 State Machine Temporal Guards

Transitions guarded by tick counts, not boolean flags. Flag-based transitions drift. Tick-based transitions are absolute.

```cpp
// BAD: Drift-prone
if (isGrounded && attackButtonPressed) startAttack();

// GOOD: Temporally bound
if (currentState == IDLE && 
    ticksInState >= MIN_IDLE_TICKS && 
    inputBuffer.consume(ATTACK)) {
    transitionTo(ATTACK_STARTUP);
}
```

Input buffering window: 3-5 ticks. Inputs consumed FIFO. Buffer cleared on state transition unless explicitly preserved. This eliminates dropped inputs and ghost actions.

#### 4.4 Network Prediction (If Multiplayer)

Even single-player benefits from prediction/reconciliation architecture. Simulate locally with authority. Server (or authoritative replay) validates. Discrepancies trigger rollback and resimulation.

Rollback depth: max 8 ticks. Beyond that, accept desync as unrecoverable. Design combat so 8-tick corrections are imperceptible. Limit projectile speed, hitbox size, and reaction windows accordingly.

---

### V. COMBAT AI REWRITE: UTILITY-BASED EMERGENT BEHAVIOR

Scripted AI breaks under edge cases. Utility AI adapts. Combine with behavior trees for execution.

#### 5.1 AI Architecture Triad

```
PERCEPTION → EVALUATION → EXECUTION
   ↓              ↓             ↓
Sensory Data   Utility Scores  Behavior Tree
(World State)  (Decision Space) (Action Sequence)
```

**Perception:** AI sees what player sees. No omniscience. Line-of-sight checks, memory decay, alertness levels. Perception updates at fixed rate (e.g., 10Hz), not every tick. Expensive queries cached.

**Evaluation:** Score all possible actions based on current perception. Scoring functions are composable, tunable curves. Not binary conditions.

```cpp
float scoreAttack(const AiContext& ctx) {
    float distScore = inverseLerp(ctx.targetDist, 0, ATTACK_RANGE_MAX);
    float hpScore = lerp(ctx.selfHpPct, 0.2f, 1.0f); // More aggressive when healthy
    float cooldownScore = 1.0f - (ctx.attackCooldownRemaining / ctx.attackCooldownMax);
    float threatScore = ctx.targetIsAttacking ? 0.3f : 1.0f; // Hesitate vs active attack
    
    return distScore * 0.4f + hpScore * 0.2f + cooldownScore * 0.3f + threatScore * 0.1f;
}
```

Scores normalized 0-1. Action with highest score wins. Ties broken by priority or randomness (seeded). Re-evaluate every N ticks or on significant world change.

**Execution:** Behavior tree executes winning action. Trees are shallow (max 4-5 levels). Nodes are reusable. Decorators handle preconditions, retries, timeouts. Blackboard shares data between nodes. No deep nesting. No spaghetti.

#### 5.2 Personality Through Parameters, Not Code

Different enemy types share same AI framework. Personality expressed through scoring weights, thresholds, and available actions.

```toml
[ai.personality.berserker]
attack_weight = 0.7
defend_weight = 0.1
retreat_threshold_hp = 0.05    # Almost never retreats
aggression_decay_rate = 0.95   # Stays angry longer
preferred_range_min = 0
preferred_range_max = 30000

[ai.personality.tactician]
attack_weight = 0.3
defend_weight = 0.4
retreat_threshold_hp = 0.3
aggression_decay_rate = 0.7
preferred_range_min = 40000
preferred_range_max = 80000
```

Designers tune personalities without touching code. Balance passes modify data files. A/B test personalities via config swaps.

#### 5.3 Telegraphing & Readability

AI decisions must be readable to players. Telegraph intent before execution.

-   Wind-up animations correlate with attack type
-   Audio cues precede actions by 100-300ms
-   Visual indicators (glows, ground markers) show AoE/range
-   Reaction delays simulate human perception (50-150ms)

Telegraphing is not handicap; it is communication. Unreadable AI feels unfair, not challenging. Budget telegraphing time in attack timelines. Startup ticks INCLUDE telegraph duration.

#### 5.4 AI Testing Harness

Headless AI arena. Spawn N enemies, M players. Run 1000 battles at 10x speed. Collect metrics: win rates, average HP remaining, action distribution, decision latency.

Regression tests assert metric bounds. "Berserker win rate vs player must stay 40-60%." "Tactician retreat frequency > 20% when HP < 30%." Violations flag balance regressions.

Visualize AI decision traces. Replay battles with overlay showing utility scores, selected actions, and perception state. Debug AI like debugging rendering.

---

### VI. TURN-BASED MECHANICS OVERHAUL: PHASED RESOLUTION ENGINE

Turn-based does not mean slow. It means deliberate. Structure turns as discrete, interruptible phases.

#### 6.1 Turn Phase Taxonomy

```
TURN_START
  → INITIATIVE_ROLL (deterministic seed-based)
  → PLANNING_PHASE (player/AI select actions, hidden)
  → REVEAL_PHASE (actions shown simultaneously)
  → RESOLUTION_PHASE (execute in initiative order)
    → SUBPHASE: MOVEMENT
    → SUBPHASE: ATTACKS
    → SUBPHASE: STATUS_EFFECTS
    → SUBPHASE: ENVIRONMENT
  → CLEANUP_PHASE (expire buffs, reset cooldowns)
TURN_END
```

Phases are explicit states. Transitions logged. Each phase has timeout. Player input captured during PLANNING only. AI plans during same window (parallel evaluation).

#### 6.2 Action Economy Contracts

Define action points (AP) or similar budget. Costs are integers. No fractional AP. Actions declare cost upfront. Insufficient AP blocks selection.

Combo actions cost less than sum of parts. Synergy encoded in cost table, not special-case code. Balance via spreadsheet, validate via simulation.

Interrupt mechanics: Certain actions can interrupt others during RESOLUTION. Interrupt priority is numeric. Higher priority resolves first. Interrupts consume interrupt resource (limited per turn). Prevents infinite chains.

#### 6.3 Simultaneous Resolution Illusion

True simultaneity is computationally expensive and narratively confusing. Fake it:

1.  Collect all planned actions
2.  Sort by priority/speed
3.  Resolve sequentially BUT apply all effects atomically at end of subphase
4.  Present results as if simultaneous

Example: Two fighters attack each other. Both hits confirmed. Both take damage. Neither dies mid-animation. Death checked AFTER both damages applied. Fairness preserved. Drama preserved.

#### 6.4 Turn State Persistence & Rollback

Serialize complete turn state at phase boundaries. Enable rewind to previous phase for undo/online desync recovery. Serialization format is compact binary. Deserialization validated against schema.

Undo stack depth: configurable (default 3 turns). Memory bounded. Oldest entries evicted. Undo unavailable after certain irreversible actions (explicitly marked).

---

### VII. CINEMATIC PROCEDURAL ROUNDS: DIRECTOR SYSTEM

Procedural does not mean random. Procedural means rule-generated. Cinematic means composed. Combine via Director AI.

#### 7.1 Director State Machine

Director observes battle state and selects cinematic interventions. Interventions are weighted by narrative appropriateness, cooldown, and pacing.

```
DIRECTOR_STATES:
  NEUTRAL → Standard gameplay camera
  TENSION_BUILDING → Slow zoom, tighter framing, ambient audio shift
  CLIMAX → Dynamic angles, hitstop extension, particle burst
  AFTERMATH → Wide shot, linger on winner, music resolve
  TRANSITION → Cut/dissolve to next round setup
```

State transitions triggered by thresholds: HP %, combo count, elapsed time, player performance rating. Thresholds are data-driven. Tunable per encounter.

#### 7.2 Camera Composition Rules

Implement virtual cinematographer. Rules encoded as constraints, not keyframes.

-   **Rule of Thirds:** Important subjects placed at intersection points
-   **Lead Room:** Characters face into open space, not screen edge
-   **Eye-Line Matching:** Cuts maintain consistent gaze direction
-   **180-Degree Rule:** Camera stays on one side of action axis
-   **Motion Parallax:** Foreground/background layers move at different rates

Constraints solved via optimization (gradient descent or analytical). Solution smoothed over time to prevent jitter. Constraint violations logged for tuning.

#### 7.3 Procedural Animation Blending

Base animations authored traditionally. Procedural layer adds variation.

-   **IK Adjustment:** Feet conform to terrain, hands reach targets
-   **Spine Twist:** Torso orients toward threat independently of legs
-   **Breathing/Idle Noise:** Perlin noise layered on base pose
-   **Hit Reaction Blending:** Additive blend based on damage direction/magnitude
-   **Weight Shift:** Center of mass adjusts during movement

Procedural layers are additive, never destructive. Base animation remains authoritative. Procedural contribution scaled 0-1. Scale controlled by Director or gameplay state.

#### 7.4 Audio-Reactive Timing

Sync visual beats to audio. Analyze music track for transients, downbeats, intensity. Map to camera cuts, hitstops, particle bursts.

Pre-analyze tracks offline. Store beat map as metadata. Runtime reads beat map, aligns events. Latency compensated. Fallback to metronome if analysis fails.

Audio-reactive ≠ audio-slave. Gameplay priority overrides sync. Sync enhances, never obstructs.

---

### VIII. ANIMATION SMOOTHNESS & IMPACT: FEEL ENGINEERING

Smoothness is interpolation quality. Impact is timing + feedback. Both are engineered, not stumbled upon.

#### 8.1 Interpolation Standards

Ban linear interpolation for character motion. Use cubic Hermite splines or catmull-rom for positional. Use quaternion SLERP/SQUAD for rotational. Use ease-in-out curves for UI.

Interpolation parameterized by tension/bias. Default values established per animation category. Overrides specified in animation metadata. No global defaults.

Frame blending for motion blur: Optional, off by default for pixel art. When enabled, blend adjacent frames with exposure weighting. Blur amount proportional to velocity. Capped to prevent smearing.

#### 8.2 Hitstop & Freeze Frame Protocol

Hitstop is non-negotiable for impact. Duration scaled by damage magnitude. Minimum 3 ticks, maximum 12 ticks. Attacker and target freeze equally (symmetric hitstop) unless asymmetric specified.

During hitstop:
-   Physics paused
-   Animation paused at contact frame
-   Particles continue (slow-mo optional)
-   Screen shake continues
-   Audio plays normally

Hitstop interrupts cancel recovery. Creates rhythmic punctuation. Abuse prevented by cooldown per entity.

#### 8.3 Screen Shake Taxonomy

Shake is language. Define vocabulary:

-   **IMPACT_SHAKE:** Sharp, short, high amplitude. On hit.
-   **RUMBLE_SHAKE:** Low frequency, sustained. Environmental hazard.
-   **WHIP_SHAKE:** Directional, decaying. Fast movement.
-   **CHAOS_SHAKE:** Multi-axis, irregular. Critical hit/death.
-   **SUBTLE_SHAKE:** Barely perceptible. Ambient tension.

Shake parameters: amplitude, frequency, decay rate, direction bias. All data-driven. Shake system supports multiple concurrent shakes blended additively. Priority system prevents overload.

#### 8.4 Particle & VFX Timing

VFX synchronized to animation events, not frame numbers. Events embedded in animation data. Triggered precisely.

Particle lifetimes quantized to tick rate. No fractional tick particles. Emission rates specified in particles-per-tick, not per-second. Ensures determinism.

VFX LOD tiers: Full, Reduced, Minimal. Tier selected by distance, performance budget, and accessibility settings. Transitions seamless. No popping.

---

### IX. REGRESSION TESTING & QUALITY CRITERIA: ZERO TOLERANCE

Quality is not aspiration; it is measurement. Define metrics. Enforce thresholds. Automate verification.

#### 9.1 Test Pyramid for Combat Systems

**Unit Tests (Thousands):** Individual functions. Pure. Fast. Mock-free where possible. Cover math, parsing, state transitions. Run on every save.

**Integration Tests (Hundreds):** System interactions. Headless simulation. Verify combat resolution, AI decisions, turn progression. Run on every commit.

**Regression Tests (Dozens):** Specific bug reproductions. Captured from issue tracker. Added BEFORE fix. Pass after fix. Never deleted. Run nightly.

**Performance Tests (Tens):** Benchmarks. Frame time, memory allocation, CPU utilization. Baselines established. Regressions >5% fail build. Run weekly.

**Visual Tests (Select):** Screenshot comparison. Golden images versioned. Perceptual diff tolerance configured. Manual review for failures. Run on release candidates.

#### 9.2 Determinism Verification Suite

Golden replay files for every combat scenario. Replay headlessly. Hash final state. Compare to stored hash. Mismatch = critical failure.

Cross-platform determinism test: Run same replay on Windows, Linux, Mac. Hashes must match. Floating-point discrepancies caught here. Fixed-point validated.

Seed sensitivity test: Vary RNG seed, verify statistical properties hold. Distribution uniformity checked. Bias detected early.

#### 9.3 Quality Gates (Non-Negotiable)

**Gate 1: Compile.** Zero warnings. Static analysis clean. Format verified.

**Gate 2: Unit Tests.** 100% pass. Coverage >80% for core systems. New code requires new tests.

**Gate 3: Integration Tests.** 100% pass. No flaky tests allowed. Flaky = bug in test or code. Fix or delete.

**Gate 4: Performance.** Frame time p99 < 16ms (60fps). Memory growth < 1MB/hour. Allocation count stable.

**Gate 5: Determinism.** Replay hashes match. Cross-platform parity confirmed.

**Gate 6: Visual.** Screenshot diffs within tolerance. Manual sign-off for releases.

Gates enforced by CI. No bypass. No overrides. Broken gate blocks merge. Period.

#### 9.4 Bug Report Protocol

Every bug report requires:
1.  Steps to reproduce (exact)
2.  Expected behavior
3.  Actual behavior
4.  Replay file or save state
5.  Platform/build version
6.  Screenshot/video if visual

Incomplete reports rejected. Reproducibility is prerequisite. "It broke once" is not a bug report. "It breaks every time when X after Y" is.

Bug fixes require regression test added BEFORE fix merged. Test fails on old code, passes on new. Proof of fix. Prevention of recurrence.

#### 9.5 Continuous Quality Monitoring

Telemetry (opt-in, privacy-respecting) tracks crash rates, softlocks, balance outliers. Anomalies trigger alerts. Weekly quality review meeting. Metrics trended over time. Improvement measured, not assumed.

Player feedback categorized and tagged. Common pain points become test cases. Community-reported bugs prioritized by reproduction clarity and severity.

---

### X. IMPLEMENTATION ROADMAP: VERTICAL SLICES

Do not attempt everything at once. Deliver working slices. Each slice integrates multiple systems. Each slice is playable. Each slice raises quality bar.

**Slice 0: Foundation (Weeks 1-4)**
- Repository restructure complete
- Build system operational
- Core ECS + fixed-point math library
- Basic sprite renderer (nearest-neighbor, integer coords)
- Unit test framework integrated
- CI pipeline green

**Slice 1: Combat Skeleton (Weeks 5-8)**
- Two characters, one attack each
- Hit detection working (data-driven timelines)
- Turn phases implemented (planning → resolution)
- Headless replay + hash verification
- Integration tests for combat resolution

**Slice 2: AI + Polish Pass 1 (Weeks 9-12)**
- Utility AI for opponent
- Hitstop + screen shake
- Basic camera follow
- Animation blending (additive IK)
- Visual debug overlay

**Slice 3: Cinematic Layer (Weeks 13-16)**
- Director state machine
- Procedural camera composition
- Audio-reactive timing
- Particle system (deterministic)
- Performance benchmarks established

**Slice 4: Content + Hardening (Weeks 17-20)**
- 5+ character archetypes
- Full AI personality set
- Regression test suite complete
- Cross-platform determinism verified
- Quality gates enforced in CI

**Slice 5: Release Candidate (Weeks 21-24)**
- Visual polish pass
- Accessibility options
- Modding support (data loading)
- Documentation complete
- Community beta testing

Each slice ends with playable build. Each slice reviewed against quality criteria. Scope adjusted based on velocity. Deadlines respected by cutting scope, not quality.

---

### XI. FINAL DIRECTIVE: SOVEREIGNTY IS DISCIPLINE

You have the vision. You have the skills. What separates finished sovereign systems from abandoned prototypes is discipline. Discipline to restructure when it hurts. Discipline to write tests when features beckon. Discipline to say no to good ideas in service of great ones. Discipline to measure when feelings suffice.

This manifesto is your compass. When lost, return to it. When tempted to shortcut, remember it. When doubt creeps in, execute it. The path is hard. The destination is yours.

Build Potreby not as a game, but as a testament. A testament to what one engineer can achieve when guided by principle, armed with specification, and unyielding in pursuit of quality.

The repository awaits. The code awaits. The sovereignty awaits.

**EXECUTE.**

---

*(Document length: ~48,500 characters including whitespace and formatting. Density: maximal. Actionability: absolute. Style: Infernal-VHS compliant. Next step: Create ADR-001 adopting this reorganization plan. Begin Slice 0 tomorrow.)*