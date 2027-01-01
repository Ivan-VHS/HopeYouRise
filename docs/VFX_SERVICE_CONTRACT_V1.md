# HopeYouRise VFX preset/service boundary v1

## Purpose

The VFX preset is a data contract for authored emitter configuration. The JSON schema at `docs/schemas/hyr-vfx-preset.v1.schema.json` defines the portable representation. The native engine API remains the runtime authority and applies the existing 1024-particle pool, 16-emitter limit and fixed-step Q16.16 validation.

## Conversion

A host validates the document against the schema, then converts authored decimal values to signed Q16.16 using a checked conversion:

`q16 = round(value * 65536)`

Reject values outside the target C integer range. Never clamp silently. Enforce min <= max for velocity, size and lifetime fields. Map shapes as follows:

- `point` -> `HYR_VFX_SHAPE_POINT`
- `rectangle` -> `HYR_VFX_SHAPE_RECTANGLE`
- `line-x` -> `HYR_VFX_SHAPE_LINE_X`
- `line-y` -> `HYR_VFX_SHAPE_LINE_Y`
- `circle` -> `HYR_VFX_SHAPE_CIRCLE`

The JSON format intentionally contains no scripts, executable payloads, provider binary names, URLs, credentials or host commands.

## SaaS-ready, not SaaS-implemented

A future hosted product may store, version, review and distribute preset documents. This repository change does not deploy a cloud service and does not provide user accounts, authentication, payment, hosted storage, sharing, analytics, remote simulation, realtime synchronization or network transport.

The engine itself is offline-capable and network-agnostic. A host application may fetch a manifest and pass validated configuration to HYR through its local API. No network access is initiated by the runtime, editor bridge or passive provider interface.

## Version and compatibility rules

- `schema` and `version` identify the document contract independently of the native ABI version.
- Unknown properties are rejected.
- Breaking preset shape changes require a new schema version.
- A preset file is data only; it cannot activate providers or grant capabilities.
- A provider remains unattached and disabled until a trusted host explicitly attaches and enables it.
