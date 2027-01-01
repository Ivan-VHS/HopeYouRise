# HopeYouRise: engine media asset conformance

This lane strengthens image/GIF/video asset preparation and reproducible import fixtures while keeping the engine separate from game-specific creative ownership.

## Use

```bash
python media_generation/prompt_builder.py --modality image --brief "Create a neutral sprite-atlas reference for engine documentation"
python media_generation/prompt_builder.py --modality gif --brief "Show a deterministic eight-frame sprite animation"
python media_generation/prompt_builder.py --modality video --brief "Capture a deterministic engine demo at a fixed tick rate"
python media_generation/prompt_builder.py --modality audio --brief "Describe an audio import fixture for a consuming game"
python media_generation/quality_gate.py
python -m unittest discover -s tests -p 'test_media_generation*.py' -v
```

## Ownership and runtime rules

HopeYouRise owns reusable runtime, import contracts and conformance fixtures. Consuming games own their characters, levels, visuals, music and authored sound. Generated previews are not engine-ready until dimensions, alpha/pixel format, pivot, atlas layout and frame timing are verified and imported through a deterministic fixture path.

This change does not add an audio-generation engine or alter simulation, collision, rollback or renderer behavior. Audio guidance exists only for consumer-owned assets and future import conformance.

GPT Image 2.6 supports images and GIF output. Sora Web/App and API were discontinued in 2026; video uses a configured local or external renderer. ChatGPT Work sound generation is interactive, not a public API.
