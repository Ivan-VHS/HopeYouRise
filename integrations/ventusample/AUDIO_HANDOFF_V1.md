# External game-audio handoff v1

VentuSample is the single specialist owner for audio creation, offline DSP, sample/music/SFX authoring, loudness review and audio asset provenance.

HopeYouRise does not embed a mixer, codec suite, audio device callback, DSP engine or audio workstation. A consuming game may emit typed cue intent and reference immutable, versioned audio resources. The trusted host/provider is responsible for device lifecycle and playback. No callback performs file I/O, allocation, logging or gameplay-state mutation.

The handoff manifest should carry: asset ID, source/project ID, version, content digest, sample format, sample rate, channel count, loudness/peak report, loop metadata, rights/provenance record and target compatibility. Missing assets degrade to silence or a declared fallback; simulation and replay state remain unaffected.

Upstream reference: https://github.com/Ivan-VHS/VentuSample
