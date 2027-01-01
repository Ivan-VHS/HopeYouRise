# Game launch and compatibility boundary

Game launch and compatibility layers are adjacent to a game engine, but they are not the engine itself.

DuckBridge / Illidia belongs in the Duck OS game catalog and launch path. It selects a game profile, prepares per-game state and dispatches to an installed compatibility provider. It is not a fork of Wine or Proton and must not be mistaken for a renderer, physics engine, ECS or game-authoring runtime.

A sensible provider selection order is:
1. launch a native Linux build directly when one is available and supported;
2. use the selected UMU/Proton-compatible runtime for a Windows build when the game profile calls for it;
3. use Wine as an explicitly configured fallback where the profile and provider support it;
4. use a separate DOSBox or virtual-machine provider for legacy/DOS or isolated guest-system needs.

Use a separate prefix/configuration per game and keep paths under the OS user's XDG-managed data/config/cache locations. A game's launch profile should declare executable identity, arguments, runtime/provider version, prefix, environment overrides, graphics/audio translation options, sandbox policy and shutdown behavior.

Keep these concerns separate:

- **HYR:** world simulation, rendering primitives, animation/presentation and engine contracts.
- **DuckBridge / Illidia:** catalog, launch profiles, runtime selection, prefixes, arguments and process lifecycle.
- **Compatibility providers:** upstream Wine, Proton/UMU, DOSBox or a virtual-machine provider, selected per game and capability.
- **Duck host:** session, permissions, windowing, device and process services.

A launcher can start an existing game through a compatibility layer; that does not mean HYR executes Windows binaries or contains that compatibility layer. Every compatibility provider needs its own license, version pin, sandbox policy and end-to-end tests.
