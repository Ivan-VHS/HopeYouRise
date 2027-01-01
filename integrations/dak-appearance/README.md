# DAK appearance adapter — Ivan-VHS/HopeYouRise

**Scope:** game-engine editor, project workspace, inspector and game HUD surfaces.

This repository contribution supplies an opt-in semantic theme adapter with three themes: Signal Gold, Ivory and Blackline. It is intentionally inert until the owning UI imports `theme.css` and sets `data-dak-theme="signal-gold|ivory|blackline"` on its visual root.

The adapter is scoped to: editor.chrome, workspace.panels, inspector, runtime.debug-hud.

**Boundary:** Does not change engine runtime, gameplay rendering, asset import or game execution.

No application files, game/engine behavior, runtime services or product-specific workflows are changed by this adapter. Treat it as a tested presentation contract; integration into a live product view requires a separate consumer change and review.

Run the contract checks from the repository root:

```sh
node --test integrations/dak-appearance/adapter.test.mjs
```

See [the canonical DAK appearance contract](https://github.com/Ivan-VHS/DAK/blob/main/distribution/dak-appearance-theme-contract.v1.json).
