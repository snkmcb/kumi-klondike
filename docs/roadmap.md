# Roadmap

The project uses a playable game to evaluate Kumihimo as a game UI runtime. Each phase should leave a reproducible test or an [integration finding](integration.md).

| Phase | Status | Evidence or next acceptance check |
| --- | --- | --- |
| 0. Host integration | Working prototype | One Vulkan pass, game-owned sprites, HUD input routing, resize and simulated scale changes. Test physical monitor transitions separately. |
| 1. Rules | Implemented | Seeded deals, legal and rejected moves, card conservation, score and undo |
| 2. Board | Implemented | Click and drag interactions, shared geometry and highlighted destinations |
| 3. HUD | Implemented | External views, two clocks, pause, victory and restart through the interaction test |
| 4. Animation | Implemented | The interaction test checks stock draws, Undo during travel and reveal, and immediate placement under reduced motion. |
| 5. Navigation | Keyboard and XInput implemented | Keys and simulated controller samples each finish a deal, restore focus after pause and return to the stock after victory. Verify connection, focus loss and repeat on a physical controller. |
| 6. Guidance | Implemented | Interaction tests compare hint outlines with card bounds after resize. The Vulkan smoke test retains a hint across a simulated 125% scale change. |
| 7. Customization | Implemented for the current session | Switch felt colors with the pointer, keyboard or controller while paused. Interaction tests check the setting across deals and track wins and best times. |
| 8. Regression and performance | Short and sustained replay implemented | [Replay a fixed deal and input sequence](development.md#replay-and-measure-a-frame), check HUD semantics over 121 cycles and compare mean, p95 and maximum CPU and GPU costs over 150 or 3,600 measured frames. |

## Upstream feedback

For each issue, record the pinned revision, the intended interaction, a minimal reproduction and the host workaround. Identify what other consumers could reuse. Compare documentation, example and API changes before proposing an upstream change. Keep card rules and scoring in this repository.
