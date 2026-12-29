# Game UI integration notes

Use the [upstream reporting workflow](../AGENTS.md#report-findings-to-kumihimo) for new findings. Keep the reproduction, workaround, report status and upstream link together.

## Baseline

The Windows build uses [Kumihimo 92d21c03](https://github.com/animu-sphere/kumihimo/tree/92d21c03b1abe41dca1fae2703c65d1da068ffef). The Win32 and Vulkan host in [main.cpp](../src/platform/windows/main.cpp) adapts the upstream Game UI window example under [Apache 2.0](../licenses/Kumihimo.txt). The build also includes the settings starter's Win32 glyph rasterizer. These example paths tie the host to a source checkout. A packaged host helper would simplify upgrades.

## Composition

[game.hpp](../src/game/game.hpp) contains the deck, rules, validation and undo snapshots. It has no UI or platform dependencies. [table.cpp](../src/presentation/table.cpp) converts input into moves. [hud.cpp](../src/ui/hud.cpp) projects score, elapsed time and dialog state into a [Kumihimo view](../ui/hud.kumihimo). The host updates game state after command dispatch returns. Game time stops during a pause while the UI runtime keeps advancing.

The game owns sprite positions and hit testing. [card_atlas.cpp](../src/platform/windows/card_atlas.cpp) generates a single 2048-square BGRA atlas with GDI+ and installed Segoe UI fonts. The host binds it once as image 64, separate from the per-frame glyph pages. The first frame fence protects the upload buffer. The atlas stays bound across swapchain changes and is destroyed after the device becomes idle.

The host emits board primitives and textured quads before the HUD commands in one draw list. Kumihimo's Vulkan backend handles batching and its Slang shaders draw both layers in the same render pass. This tests texture ownership and ordering while keeping the first renderer small. A separate game graphics pipeline and synchronization across engines remain untested.

The same logical viewport drives card layout and HUD resizing. The minimum client area is 800 by 600 logical units. Long runs reduce card size to keep the exposed corners readable. Resizing cancels a board gesture.

The Hint command on Kumihimo 92d21c03 uses a string signal for the footer and game-owned outlines for the preview. The table stores pile and card indices so each frame uses the current card bounds. Grouping Hint and Undo in a nested row keeps both click targets fixed when the footer text changes width. The interaction test checks the outlines at 960 × 640, 1100 × 760 and 880 × 608 logical units. Existing commands and layout controls covered this interaction without an upstream change.

## Pause settings and session records

Players can preview a felt color without leaving the pause dialog or advancing game time. On Kumihimo 92d21c03 the [Game UI example](https://github.com/animu-sphere/kumihimo/blob/92d21c03/examples/game-ui/ui/game-ui.kumihimo) shows how to bind a Switch. The board reads the same signal through the HUD, so the host needs no second copy of the setting. The table updates the win count and best time on the winning move. Refreshing the dialog cannot count a win twice.

Use lower-case names such as `blue_felt` for bindings. The initial `blueFelt` spelling produced a `binding_name` diagnostic followed by `invalid_identifier` and `unknown_action` for the generated activation event. Correcting the name cleared all three diagnostics. The first diagnostic identified the host error. No upstream fix was needed.

Resume comes first to receive initial focus. Up and Down dispatch `Navigate` inside the dialog. The pointer test now locates each dialog control by its ID and inspected border box so changes to the number of rows do not invalidate click coordinates.

## Keyboard focus across dialogs

On Kumihimo 92d21c03, the board cards are sprites without runtime node IDs. The table keeps the focused pile and card index while a dialog is open and draws the focus outline from current geometry after resume. This also works across a resize. A new deal resets keyboard focus to the stock.

The [modal guide](https://github.com/animu-sphere/kumihimo/blob/92d21c03/docs/guides/modal-dialog.md) and Vulkan menu example cover the runtime side. Dispatch one logical `Activate` or `Cancel` with keyboard source while the dialog owns input. Outside dialogs, a previous pointer press can leave a HUD button focused, so the table handles board activation directly. The interaction test checks initial focus on Resume and New Game and plays through both dialogs. This is host routing policy. No upstream change is needed.

## Gamepad navigation

Players use the same board focus with a keyboard or controller. The [Windows adapter](../src/platform/windows/gamepad.hpp) polls one XInput slot while the window is in the foreground. Losing focus or disconnecting resets held input. When no device is available the host scans at most once per second.

The [Vulkan menu navigator](https://github.com/animu-sphere/kumihimo/blob/92d21c03/examples/vulkan-menu/host/gamepad.hpp) handles stick thresholds, directional repeat and A/B press edges. The table routes dialog activation and cancellation with `CommandSource::gamepad`. Undo and New Game use local X/Y press edges during play. The example covers the navigation policy without a change to Kumihimo.

## Inspecting HUD controls during replay

On Kumihimo 92d21c03, the interaction test reads `Runtime::semantic(id)` after input dispatch. When Pause opens, Resume has focus and the underlying Undo button remains in the semantic tree with no enabled actions. After Resume, Undo is enabled again. The test also checks the felt switch's selected state and the victory button's accessible name and focus.

These checks use the existing author IDs. The host [replays table input](development.md#replay-and-measure-a-frame) because the stock, deal and undo history live outside the UI tree. No upstream change is needed for this scenario.

## Input finding for upstream documentation

**Status** — Open documentation request [animu-sphere/kumihimo#747](https://github.com/animu-sphere/kumihimo/issues/747). The [upstream guide](https://github.com/animu-sphere/kumihimo/blob/main/docs/architecture/input.md#sharing-input-with-a-world) offers every event to the UI first. We asked how to finish the sequence when the host takes exclusive control after the press. The interaction test covers the local workaround on Kumihimo 92d21c03.

1. Mount a full-screen stack and column with `pointer_through` on both containers. Place a button in the header.
2. Dispatch a pointer down in the transparent middle. When the runtime returns `claimed == false`, route the gesture to the game and deliver its release only to the game.
3. Click the header button with the same pointer ID.

In the interaction test, the first Pause click after drawing a card did not execute. Sending `PointerCancel` to the runtime when the board accepts the unclaimed press fixed the sequence. Win32 retains mouse capture across HUD boundaries and the game keeps the drag until release or cancellation. A modal blocks board input even when the pointer misses the dialog.

An upstream example could document how to end an unclaimed sequence when the host takes exclusive control. The acceptance test is a world click followed by a working HUD click, plus a world drag over a HUD control without activating it. This finding concerns gesture ownership. No change to Kumihimo core has been established as necessary.

## Card motion

Players can undo a move while the cards travel or while the exposed card turns over. The game commits the entire move immediately. The table keeps only the starting rectangles, destination, reveal location and animation time. It captures rectangles before the move because revealing a card can change column spacing. A new board press, pause or resize settles the cards before further interaction.

Following the [Game UI example](https://github.com/animu-sphere/kumihimo/blob/92d21c03b1abe41dca1fae2703c65d1da068ffef/examples/game-ui/game/game.hpp), the host sets the preference with `Change::motion`. Windows supplies it through `SPI_GETCLIENTAREAANIMATION` at startup and on `WM_SETTINGCHANGE`. The table reads `Runtime::motion()` for its own sprites. Only full motion starts an animation. Switching to reduced motion also settles any active move. The existing API covers this use case.

## Sustained replay

One [long benchmark](development.md#replay-and-measure-a-frame) on an NVIDIA RTX A5000 with Kumihimo 92d21c03 measured 3,600 frames after 30 warm-up frames. The Windows Release build ran at 960 × 640 with seed 42.

| Interval | Mean (ms) | p95 (ms) | Maximum (ms) |
| --- | ---: | ---: | ---: |
| CPU table | 0.088 | 0.544 | 1.032 |
| CPU record and submit | 0.826 | 1.143 | 24.086 |
| GPU | 1.062 | 2.434 | 10.706 |

The CPU recording interval includes queue submission. Its peak exceeded 24 ms, but the aggregate measurements cannot isolate the cause. The GPU interval includes any wait for the swapchain image. Treat these values as a single observation. Repeat on the same system and trace individual frames before attributing spikes to the runtime.

## Evidence and limits

- [Rules tests](../tests/rules.cpp) cover 100 seeded deals, card conservation, stock recycling, legal and illegal moves, automatic reveals, scoring and undo. The shuffle uses the standard library, so identical seeds across toolchains are not guaranteed.
- [Interaction test](../tests/interaction.cpp) drives the real HUD runtime without a window. It covers transparent input, pause and resume, clock separation, undo, dragging over Pause, resize, all 52 foundation moves, a final score of 625 and a new game.
- The Vulkan smoke test passed on an NVIDIA RTX A5000 with synchronization validation. The board and paused dialog were inspected at 960 by 640 and 1100 by 760. A simulated 1.25x scale change verified the logical width. Physical monitor transitions and other GPUs remain unverified.
- The interaction test compares card draw commands before a move and after Undo during travel and reveal. It also changes motion preferences during play. Live Windows settings changes remain unverified.
- The interaction test also finishes a deal with keyboard input and simulated XInput samples. It checks held buttons on connection and refocus, stick drift and repeat. Physical controllers and live device switching remain unverified.
- Testing HUD typography with a production text shaper remains open. The current HUD uses placeholder shaping with Windows glyphs.
