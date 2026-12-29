# Backlog

Start with KL-001. Move an entry to [current tasks](current.md) when work begins. Follow the [task lifecycle](direction.md#task-lifecycle) and leave gaps in the ID sequence intact.

## P0

### KL-001 — Continuous integration

Catch rule and UI regressions on pushes and pull requests. Pin the Vulkan SDK and Slang setup for reproducible builds.

The workflow must show failures for Rules on Ubuntu with GCC and Clang, and for Rules, Interaction and the application build on Windows with MSVC. Keep GPU checks separate from ordinary CI.

### KL-002 — Compose an independent game renderer with the HUD

Test a minimal game pipeline and the Kumihimo HUD on the same Vulkan device. Compare draw order, synchronization, resource lifetimes and resize behavior with the shared path.

Provide a reproducible scene, synchronization validation results, a comparison with the baseline and a decision on upstream feedback.

## P1

### KL-003 — Production text shaping

Evaluate a production shaper against the placeholder. Document reproducible checks for font selection, shaping, missing glyphs and HUD layout.

### KL-004 — Physical input and display scaling

Check OS and device behavior beyond simulated input. Record results for a physical XInput controller, disconnection and reconnection, focus loss and recovery, and moving between monitors with different DPI settings. Identify any untested cases.

### KL-005 — HUD themes and UI scale

Let players adjust HUD appearance and scale. Add regression tests across multiple viewport sizes showing that drawing and hit testing stay aligned and that dialogs and focus still work after changes.

### KL-006 — Windows distribution

Let players try the game without building it. Package the executable, UI, shaders and required licenses. Verify launch outside the build tree and document runtime and GPU requirements.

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

Use the results of KL-003 to evaluate Japanese and English UI text. Check fonts, changing string widths, wrapping, focus and hit regions in both languages.

## P3

### KL-013 — Evaluate Draw 3

Start only when the variant would answer a specific game UI question. Document the decision and rationale. If adopted, add regression tests for rules, controls and the HUD.
