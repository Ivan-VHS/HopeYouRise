# Upstream source snapshots (non-canonical)

These documents preserve the wording of pinned Reaper source documents for traceability. They are not the current project constitution.

The current canonical architecture is docs/ARCHITECTURE.md. In particular, any historical paragraph that describes an embedded HYR audio mixer, codec stack or audio-device callback is superseded: no such module is imported into engine/hyr/. Audio authoring, DSP and audio assets remain with VentuSample.

Likewise, any phrase suggesting that HYR is itself a fighting game is superseded. HopeYouRise is the reusable engine; Potreby remains a separate consuming game.
