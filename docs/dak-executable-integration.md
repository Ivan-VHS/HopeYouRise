# DAK executable integration — HopeYouRise

**Role:** `deterministic-game-engine-wasi-abi-provider`  
**Target:** `wasm32-wasip1` · **ABI:** `hyr-dak-wasi-v1`

## Engine contract

- Input: Engine-owned deterministic simulation primitives.
- Input: Explicit game content and fixed-step inputs.
- Output: Portable engine worker module.
- Output: Stable state hash and versioned event receipts.

## Responsibility split

HopeYouRise owns reusable engine behavior and deterministic simulation contracts. Consuming games own their rules, fighters, levels and authored content. Windowing, input devices, audio devices, GPU, clock and filesystem access remain host responsibilities and are not granted merely by declaring a WASI capability.

The common envelope, packer and verifier are in [DAK/formats/dak-exec](https://github.com/Ivan-VHS/DAK/tree/main/formats/dak-exec). This profile establishes the planned engine ABI; it does not claim that a full game runtime or DAK kernel adapter is complete.
