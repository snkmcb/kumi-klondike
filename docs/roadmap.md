# Roadmap

Use playable Klondike to evaluate Kumihimo as a game UI runtime. Each milestone should leave a reproducible test or an [integration finding](integration.md). See the [development direction](direction.md) for design and verification principles, the [backlog](backlog.md) for acceptance criteria and [current tasks](current.md) for work in progress.

## Goals by priority

| Priority | Goal | What success looks like |
| --- | --- | --- |
| P0 | Reliable regression checks | Pull requests and pushes to main check standalone rules across toolchains. A manual workflow builds the Windows game and runs interaction tests. |
| P0 | Independent Vulkan rendering | A small experiment demonstrates how a game renderer and HUD share a device with explicit synchronization and resource ownership. The shared path remains available for comparison. |
| P1 | Readable, adaptable UI | Production text shaping, themes and scaling preserve layout, input alignment and focus. |
| P1 | Windows play outside development | A standalone package launches outside the build tree. Physical controller and mixed-DPI checks establish what players can expect. |
| P2 | Reusable UI patterns | Test notifications, contextual actions, localization and persistent preferences where they improve play. |
| P2 | Comparable performance data | Fixed replays support comparisons across GPUs, resolutions and workloads. |
| P3 | Additional game modes | Consider variants such as Draw 3 when they answer a concrete UI question. |

## Playable baseline

| Phase | Status | Evidence or next acceptance check |
| --- | --- | --- |
| 0. Host integration | Working prototype | One Vulkan pass, game-owned sprites, HUD input routing, resize and simulated scale changes. Test physical monitor transitions separately. |
| 1. Rules | Implemented | Seeded deals, legal and rejected moves, card conservation, score and undo |
| 2. Board | Implemented | Click and drag interactions, shared geometry and highlighted destinations |
| 3. HUD | Implemented | External views, two clocks, pause, victory and restart through the interaction test |
| 4. Animation | Implemented | The interaction test checks stock draws, Undo during travel and reveal, and immediate placement under reduced motion. |
| 5. Navigation | Keyboard and XInput implemented | Keys and simulated controller samples each finish a deal, restore focus after pause and return to the stock after victory. Verify connection, focus loss and repeat on a physical controller. |
| 6. Guidance | Implemented | Interaction tests compare hint outlines with card bounds after resize. The Vulkan smoke test retains a hint across a simulated 125% scale change. |
| 7. Customization | Implemented for the current session | Change felt color, HUD theme and size independently while paused. Interaction tests check focus, hit regions and settings across deals. See [HUD appearance](integration.md#hud-appearance). |
| 8. Regression and performance | Short and sustained replay implemented | [Replay a fixed deal and input sequence](development.md#replay-and-measure-a-frame), check HUD semantics over 121 cycles and compare mean, p95 and maximum CPU and GPU costs over 150 or 3,600 measured frames. [Compare two resolutions and felt paths](integration.md#resolution-and-felt-comparison) and inspect individual frames. |
