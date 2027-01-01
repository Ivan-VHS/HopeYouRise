# HopeYouRise — ChatGPT GIF and Video Workflow

## Purpose

Use ChatGPT as a manual partner for accurate visual explainers and motion assets. The profile at `config/chatgpt-motion-profile.v1.json` defines the project truth rules; reusable prompts are in `prompts/CHATGPT_GIF_VIDEO_PROMPTS.md`.

## Workflow

1. Choose one implemented product workflow or source-verified runtime capability.
2. Capture current application state or collect the exact source/test evidence.
3. Prepare a concise brief with one primary action, duration, frame ratio, visual style and continuity anchor.
4. Paste the prompt into ChatGPT and attach only approved source material.
5. Request a GIF for a single repeating interaction or a video for a multi-step explanation.
6. Review the returned media against the real source. Mark unimplemented or illustrative states as concept visuals.
7. Keep the prompt, input references, generation notes, output and output hash together.

## Repository-specific truth rules

- HopeYouRise is a reusable game engine, not a game; demos must use neutral sample assets.
- Do not copy Potreby fighters, characters, arenas or game-specific rules into engine examples.
- Only show runtime capabilities present in the C17 source and current tests.
- Do not invent frame-rate, performance, memory or determinism guarantees; use measured outputs only when a real benchmark receipt exists.

## Output targets

- **GIF:** sprite animation, collision and camera demos (3–8 seconds).
- **Video:** engine architecture and deterministic runtime explainers (20–60 seconds).
- Keep UI text legible, use stable framing and avoid excessive camera movement.
- For loops, verify first/last frame continuity and absence of flicker.
- Never substitute generated media for genuine screenshots, build receipts, test outputs or runtime traces.

## Acceptance gate

Verify visual fidelity, technical correctness, temporal coherence, accessibility, privacy, rights and provenance. Any metric or state shown must have a traceable source. A polished animation is not an implementation or benchmark result.

## ChatGPT integration boundary

Generation occurs in the ChatGPT interface. This workflow does not assume a private ChatGPT API, auto-upload local assets or store credentials in the repository.
