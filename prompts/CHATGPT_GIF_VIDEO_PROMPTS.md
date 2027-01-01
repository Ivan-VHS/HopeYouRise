# HopeYouRise — ChatGPT Motion Prompt Pack

## Product or engine video

> Create a technical video showcase for HopeYouRise, a reusable C17 game engine. Use generic sample geometry and assets, not Potreby or another consuming game's characters/content. Demonstrate only these source-verified engine primitives: [list exact primitives and test/source references]. Make the engine/game boundary explicit. Use actual test output if showing state hashes or deterministic replay. Do not invent runtime APIs, renderer support, performance figures or unsupported platform claims.

## GIF / seamless loop

> Create a seamless GIF demonstrating this one HopeYouRise primitive: [sprite animation / collision query / camera rig / scene edit]. Use neutral generic assets and a fixed camera. Keep motion deterministic and show only behavior supported by the supplied implementation. Do not add game-specific characters, fake debug values or unsupported effects.

## Review against implementation

> Review this HopeYouRise animation against the supplied C17 source and tests. Flag unsupported engine capabilities, fabricated performance numbers, game-specific content leakage, incorrect state transitions, unstable timing or renderer behavior not present in the implementation.

## Forbidden additions

- Potreby character/arena content
- invented engine APIs
- unsupported renderer features
- fake FPS benchmarks
- fake memory figures
- unimplemented rollback claims
- game-specific mechanics

Use one action per scene and keep all factual text separate from artistic direction. Source code, current UI captures and measured execution receipts outrank generated visual suggestions.
