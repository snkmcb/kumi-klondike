# Backlog

Move an entry to [current tasks](current.md) when work begins. Follow the [task lifecycle](direction.md#task-lifecycle) and leave gaps in the ID sequence intact.

## P1

### KL-004 — Physical input and display scaling

Paused after the [USB DualSense experiment](integration.md#gamepad-navigation). The device exposed no XInput slot. [Kumihimo #757](https://github.com/animu-sphere/kumihimo/issues/757) tracks held Circle triggering Cancel on reconnect and refocus. Repeat both scenarios when upgrading Kumihimo.

Resume with a physical XInput controller to verify navigation, repeat, disconnection, reconnection and focus recovery in the normal game. Check moving between monitors with different DPI settings separately. Record results and identify any untested cases.

## P2

### KL-008 — Broader performance measurements

Compare the fixed replay across available GPUs, resolutions and workloads. Record environments and limitations, and isolate the causes of frame time peaks where the evidence permits.

### KL-009 — Toast notifications

Give players temporary feedback without intercepting input. Verify display duration, clock behavior, stacking with dialogs, input pass-through and reduced motion.

### KL-010 — Context menus

Anchor actions to a card. Check positioning as the card moves and near viewport edges, input ownership and dismissal by keyboard and gamepad.

### KL-011 — Persistent settings and records

Retain preferences and results between sessions. Verify restoration after restart, defaults, recovery from corrupt data and the values shown in the HUD.

### KL-012 — Localization

Use the [HUD text shaping results](integration.md#hud-text-shaping) to evaluate Japanese and English UI text. Check fonts, changing string widths, wrapping, focus and hit regions in both languages.

## P3

### KL-013 — Evaluate Draw 3

Start only when the variant would answer a specific game UI question. Document the decision and rationale. If adopted, add regression tests for rules, controls and the HUD.
