# Game UI integration notes

Use the [upstream reporting workflow](../AGENTS.md#report-findings-to-kumihimo) for new findings. Keep the reproduction, workaround, report status and upstream link together.

## Static artwork in the HUD

The [HUD](../ui/hud.kumihimo) pairs the card emblem with KUMI KLONDIKE. With Kumihimo v0.12.3 the host can bind a static image once before mounting the view. The [HUD runtime](../src/ui/hud.cpp) binds a logical handle to an [external texture slot](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/include/kumihimo/ui/runtime.hpp). The view uses `ExternalTextureView` so the icon participates in row layout and modal dimming. The [Windows decoder](../src/platform/windows/render/emblem.cpp) reads the 32 pixel PNG from the executable's icon group. The renderer uploads it alongside the card atlas and retains both images until shutdown.

The interaction test checks the emitted image and spacing between the icon, title, score and Pause at four viewport sizes with both HUD sizes. No upstream change is needed.

## Holding Stop during timed play

With Kumihimo v0.12.3 (`2a354a5`), a button claims the pointer press and activates on release. A host that advances its simulation until the command arrives can therefore take extra turns while a player holds Stop. The table suspends automatic steps on a claimed press and resolves the command on release. An unclaimed board press ends automatic play immediately. The HUD projects the timer state through a single button label.

The interaction test holds Stop for two simulated seconds at 800 × 600 with Large HUD, checks the board and verifies the semantic name returns to Auto. This uses the documented dispatch boundary and needs no upstream change.

## Windows host and application icon

With Kumihimo v0.12.3, the [window](../src/platform/windows/window/window.cpp) owns native input and the [renderer](../src/platform/windows/render/vulkan_renderer.cpp) computes the effective scale from the swapchain extent. Pointer conversion uses that same scale. After separating the host, both Vulkan paths passed the scripted DPI and fullscreen checks on an RTX A5000. Each pair of smoke captures matched its pre-split baseline byte for byte.

The game uses a woven diamond inspired by the [Kumihimo braid](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/docs/assets/README.md) and its own navy card back. The executable embeds the icon and the window class selects both native sizes. At 96 DPI the extracted Release package exposed 32 and 16 pixel icons through both shell extraction and the live window class. Other display scales and the actual taskbar and Alt+Tab presentation remain unverified. This belongs to the Windows host and needs no upstream change.

## Windows package relocation

The original host embedded absolute build paths. Moving the executable could silently load the developer's HUD and shaders while the build tree existed. The Windows host now resolves both asset directories from the executable path. Kumihimo v0.12.0 accepts the same view sources and shader bytes without changes. This was a host packaging issue and needs no upstream report.

The [Release ZIP check](development.md#package-for-windows) passed on an RTX A5000 with Kumihimo v0.12.0. The extraction path included spaces and Japanese characters. Each smoke run started from a separate empty working directory outside the build tree. Both pairs of captures matched byte for byte across renderers, with aligned HUD bars and a centered pause dialog. A clean PC without development tools and other GPU drivers remain unverified.

## Baseline

The Windows build uses [Kumihimo v0.12.3](https://github.com/animu-sphere/kumihimo/tree/2a354a5d019c81770132a2d6f0960b43a7f0bbd4). The Win32 and Vulkan host in [src/platform/windows/](../src/platform/windows/) adapts the upstream Game UI window example under [Apache 2.0](../licenses/Kumihimo.txt). The build also includes the settings starter's Win32 glyph rasterizer. These example paths tie the host to a source checkout.

[Kumihimo #753](https://github.com/animu-sphere/kumihimo/issues/753) (withdrawn, closed) proposed a shared presentation adapter. The [UI portability requirement](architecture.md) already holds for this experiment. Both paths use the same HUD and dialog sources in `ui/` and `src/ui/`. The Vulkan annotations in [felt.slang](../src/platform/windows/render/felt.slang) belong to the game renderer. Both paths use Vulkan, so portability across graphics APIs remains unverified.

## HUD appearance

On Kumihimo v0.12.1 (`c1327263`), [the HUD](../src/ui/hud.cpp) reads the bound switches before and after input dispatch. When either changes, it starts with the selected palette and applies the size settings in one `Change::theme` update. Starting with a fresh palette lets the [style defaults](../ui/hud.style.kumihimo) take effect again when Large HUD is turned off. Keep the view mounted so the focused switch and open dialog survive the update.

The bar text uses authored size tokens. Buttons and dialog titles use the runtime's UI and heading font roles. Increasing both sets of sizes and the button padding keeps the visible controls and their hit regions together. The dialog panel allows up to 440 logical units for the enlarged one-line record. Card geometry and the host's DPI conversion stay unchanged.

The [interaction test](../tests/interaction.cpp) exercises all four combinations at 800 × 600, 880 × 608, 960 × 640 and 1100 × 760. It matches the painted Pause rectangle to inspection, clicks inside the added width after resize and checks focus and restart with keyboard and simulated XInput. The [typography test](../tests/typography.cpp) checks both sizes with placeholder and Noto Sans text. These checks passed on Windows with MSVC. The documented theme API covered this case without a workaround or upstream request.

## HUD text shaping

The [optional typography check](development.md#compare-hud-text-shaping) uses Kumihimo v0.12.1 with HarfBuzz 10.2.0 and FreeType 2.13.3. The host supplies a borrowed `TextShaper` when mounting the HUD. No view or style changes are needed to compare fonts.

Keep shaping and rasterization paired. The settings starter's Win32 rasterizer interprets placeholder IDs as Unicode scalars. A real shaper returns indices into specific faces. For production rendering, follow the [Vulkan menu example](https://github.com/animu-sphere/kumihimo/blob/c1327263ed5a143db5814992a8b9f98af2536539/examples/vulkan-menu/host/menu.hpp) and let the same `FontShaper` outlive both the HUD and the glyph cache. Normal play still uses the placeholder and Windows glyphs.

At 960 × 640, the score and time moved from x = 379.5 to 400.991 as their width changed from 216 to 188.416 logical units. All three viewport sizes kept guidance visible and focused Resume or New Game on dialog entry. Noto Sans formed one glyph for `fi`. For `Aス`, the Latin face alone produced glyph zero and a `missing_glyph` warning. Adding Noto Sans JP as fallback preserved the Latin face for A and supplied the second glyph without a warning. Both bitmaps had nonzero coverage.

### Switching HUD labels

On Windows x64 Release with [Kumihimo v0.12.3](https://github.com/animu-sphere/kumihimo/tree/2a354a5d019c81770132a2d6f0960b43a7f0bbd4), the [typography test](development.md#compare-hud-text-shaping) switches between English and Japanese while the pause dialog is open. Keep widget and command IDs stable and update both button labels in one runtime update. Resume retained focus in both directions, its accessible name changed with its text, and clicks just inside the left edge activated both controls after layout changed.

Noto Sans with Noto Sans JP fallback produced these widths in logical units at all four tested viewport sizes, including 800 × 600.

| Text or control | Normal HUD | Large HUD |
| --- | ---: | ---: |
| Pause button | 77.578 | 96.886 |
| 一時停止 button | 94 | 118 |
| Recycle the waste | 132.672 | 165.84 |
| 捨て札を山札に戻す | 144 | 180 |

The sampled labels stayed on one line with no missing glyphs. Both hints fit between New Game and Hint. Ordinary string inputs covered this interaction without a workaround or upstream request. The experiment supplies translated strings directly. It leaves catalog selection, the rest of the game copy and on-screen Japanese rasterization unverified. Normal play remains in English.

### Session records in auto-sized dialogs

**Resolved in v0.12.1.** [Kumihimo #754](https://github.com/animu-sphere/kumihimo/issues/754) closed with [#755](https://github.com/animu-sphere/kumihimo/pull/755) at [e4a32235](https://github.com/animu-sphere/kumihimo/commit/e4a32235d7ad2795be6678f004def09ce8c06f99). Kumihimo now tolerates up to 1/64 logical unit of rounding error when deciding whether to wrap. Both shapers used here include the fix.

On v0.12.0 (6f669b62), calling `sessionResult(12, 185)` with Noto Sans Regular made `Session wins  12      Best  03:05` the widest label in both dialogs. Subtracting 34 units of insets from the panel width left 228.911987305 units, one float step below the natural width of 228.912002563. The record wrapped to two lines in Pause and Victory. The placeholder stayed on one line.

The [typography regression](../tests/typography.cpp) now requires the rendered record to match the unconstrained single-line run. On Windows x64 Release it failed on v0.12.0 at 880 × 608 with Noto Sans. On v0.12.1 (c1327263), both shapers kept the record on one line in both dialogs at 880 × 608, 960 × 640 and 1100 × 760.

## Composition

[game.hpp](../src/game/game.hpp) contains the deck, rules, validation and undo snapshots. It has no UI or platform dependencies. [table.cpp](../src/presentation/table.cpp) converts input into moves. [hud.cpp](../src/ui/hud.cpp) projects score, elapsed time and dialog state into a [Kumihimo view](../ui/hud.kumihimo). The host updates game state after command dispatch returns. Game time stops during a pause while the UI runtime keeps advancing.

The game owns sprite positions and hit testing. [card_atlas.cpp](../src/platform/windows/render/card_atlas.cpp) generates a single 2048-square BGRA atlas with GDI+ and installed Segoe UI fonts. The host binds it once as image 64, separate from the per-frame glyph pages. The first frame fence protects the upload buffer. The atlas stays bound across swapchain changes and is destroyed after the device becomes idle.

By default the host emits board primitives and textured quads before the HUD commands in one draw list. Kumihimo's Vulkan backend handles batching and its Slang shaders draw both layers in the same render pass.

The same logical viewport drives card layout and HUD resizing. The minimum client area is 800 by 600 logical units. Long runs reduce card size to keep the exposed corners readable. Resizing cancels a board gesture.

The Hint command on Kumihimo 92d21c03 uses a string signal for the footer and game-owned outlines for the preview. The table stores pile and card indices so each frame uses the current card bounds. Grouping Hint and Undo in a nested row keeps both click targets fixed when the footer text changes width. The interaction test checks the outlines at 960 × 640, 1100 × 760 and 880 × 608 logical units. Existing commands and layout controls covered this interaction without an upstream change.

### Independent felt pipeline

The [comparison target](development.md#compare-vulkan-renderers) checks whether keyboard focus and the pause dialog still appear above a game-owned background. With Kumihimo v0.12.0 on Windows x64 Release, NVIDIA RTX A5000 driver 597.16, both paths passed synchronization validation. The gameplay and resized pause captures each matched their shared counterpart byte for byte. Both retained the hint and keyboard focus after the simulated scale change. The interaction test checks that separating either felt color leaves every remaining draw command unchanged.

| Concern | Shared path | Independent smoke path |
| --- | --- | --- |
| Draw order | Kumihimo draws felt, cards and HUD in list order. | The host draws an opaque full-screen triangle first, then calls `set_target` and `submit` for cards and HUD in the same subpass. |
| Synchronization | Uploads precede drawing. The draw submission waits for image acquisition at color output. | The same queue and attachment ordering cover both pipelines. No intermediate texture, barrier or extra semaphore is needed. |
| Lifetime | The host retires frames after slot fences and keeps the deck bound across resize. | Shader modules live through pipeline creation. Push constants carry color. The host destroys the pipeline and layout after device idle and before destroying the pass. |
| Resize | Rebuild swapchain targets after device idle and update the logical viewport. | Reuse the pipeline with the same render pass and set viewport and scissor from the new pixel extent. |

The first host shader used `SV_VertexID`. Slang emitted a BaseVertex read and validation reported `VUID-VkShaderModuleCreateInfo-pCode-08740` because the device did not enable shaderDrawParameters. Using `SV_VulkanVertexID` as in [Kumihimo's shader](https://github.com/animu-sphere/kumihimo/blob/6f669b62075a5f1cedb7a8cf5e8092e2ec247846/backends/vulkan/shaders/primitive.slang) removed the DrawParameters capability. This was a host shader mistake. The existing [Vulkan target contract](https://github.com/animu-sphere/kumihimo/blob/6f669b62075a5f1cedb7a8cf5e8092e2ec247846/backends/vulkan/include/kumihimo/vulkan/renderer.hpp) covered composition, so no upstream request is needed. Keep the simpler shared path for play. Separate queues, cross-engine synchronization and other GPUs remain unverified.

## Card actions on host-rendered sprites

On Kumihimo v0.12.3 (`2a354a5d`), the [ContextMenu guide](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/docs/guides/menu-context.md) describes an explicit root-logical point and a separate target for visibility. The [HUD](../ui/hud.kumihimo) uses the screen as that target. Only the table can pick a sprite, so it handles secondary presses and focused-card shortcuts directly. The required open command ignores generic requests on the screen. This avoids a second tree of invisible controls over the cards.

Open the menu on the first column and resize from 800 × 600 to 1100 × 760. Kumihimo clamps a requested point to the viewport. To follow a moving card, the [table](../src/presentation/table.cpp) recomputes that point from the focused card after resize. In the last column it leaves room for the rank above the menu. Opening settles animation at the committed position. A menu move closes the overlay before the card travels.

The [interaction test](../tests/interaction.cpp) passed on Windows x64 Release with MSVC. It checks positioning, disabled commands, a foundation move and Undo, cancelled presses, outside clicks on the stock and Pause, keyboard focus and simulated XInput dismissal. The [capture](screenshots/card-menu.png) shows the large Night HUD on an RTX A5000. Physical controller input remains unverified. The documented API covered this case without an upstream request.

## Undo feedback and pointer ownership

**Resolved in v0.12.3.** [Kumihimo #761](https://github.com/animu-sphere/kumihimo/issues/761) closed with [#762](https://github.com/animu-sphere/kumihimo/pull/762) at [ed5f7b73](https://github.com/animu-sphere/kumihimo/commit/ed5f7b739067b3efc8d688a5a685d5641d2e8101). On v0.12.2, pressing the center of a Notice claimed the press even inside a pointer-transparent row. Setting `pointer_through` on Notice produced a `view_property` diagnostic. A styled Text let the press through but lost the status role.

The [HUD](../ui/hud.kumihimo) now sets `pointer_through: true` on the bottom row and its [Notice](screenshots/undo.png). As the [Toast guide](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/docs/guides/toast.md) explains, the setting covers the passive parts of a Notice while leaving buttons interactive. The host still owns the five-second deadline on the UI clock. Each Undo resets it. A hint or new deal clears the message.

On v0.12.3 (`2a354a5d`, Windows x64 Release), the [interaction test](../tests/interaction.cpp) repeated the center press and checked the mark and message at four viewport sizes with Large HUD. Each press reached the board and each release ended the gesture. Both Undo results expose a named status. With full and reduced motion, the notice expired behind the pause dialog while Resume retained focus.

## Pause settings and records

On Kumihimo v0.12.3 (`2a354a5d`), the [Windows host](../src/platform/windows/storage/profile.cpp) reads a versioned profile before opening the window. As in the [settings starter](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/examples/settings-starter/main.cpp), the host restores the switch signals in a runtime update. Restoring the signals bypasses input dispatch, so the [HUD](../src/ui/hud.cpp) also applies the matching theme in that update. The table owns the numeric records. Only the formatted label enters the view.

Normal exit writes changed values to a temporary file and replaces the previous profile after the stream closes successfully. Missing or invalid data leaves the player with default settings and no wins. Scripted runs skip the profile. The interaction test checks restoration and the rendered label. Four Windows x64 Release launches with an isolated local data directory verified first use, two restarts retaining 12 wins and a best time of 03:05 while toggling all three switches, and recovery after replacing the file with invalid text. Rules, interaction, typography and Vulkan smoke checks passed on the pinned revision. This is host storage logic and needs no upstream change.

Players can preview a felt color without leaving the pause dialog or advancing game time. On Kumihimo 92d21c03 the [Game UI example](https://github.com/animu-sphere/kumihimo/blob/92d21c03/examples/game-ui/ui/game-ui.kumihimo) shows how to bind a Switch. The board reads the same signal through the HUD, so the host needs no second copy of the setting. The table updates the win count and best time on the winning move. Refreshing the dialog cannot count a win twice.

Use lower-case names such as `blue_felt` for bindings. The initial `blueFelt` spelling produced a `binding_name` diagnostic followed by `invalid_identifier` and `unknown_action` for the generated activation event. Correcting the name cleared all three diagnostics. The first diagnostic identified the host error. No upstream fix was needed.

Resume comes first to receive initial focus. Up and Down dispatch `Navigate` inside the dialog. The pointer test now locates each dialog control by its ID and inspected border box so changes to the number of rows do not invalidate click coordinates.

## Keyboard focus across dialogs

On Kumihimo 92d21c03, the board cards are sprites without runtime node IDs. The table keeps the focused pile and card index while a dialog is open and draws the focus outline from current geometry after resume. This also works across a resize. A new deal resets keyboard focus to the stock.

The [modal guide](https://github.com/animu-sphere/kumihimo/blob/92d21c03/docs/guides/modal-dialog.md) and Vulkan menu example cover the runtime side. Dispatch one logical `Activate` or `Cancel` with keyboard source while the dialog owns input. Outside dialogs, a previous pointer press can leave a HUD button focused, so the table handles board activation directly. The interaction test checks initial focus on Resume and New Game and plays through both dialogs. This is host routing policy. No upstream change is needed.

## Gamepad navigation

Players use the same board focus with a keyboard or controller. The [Windows adapter](../src/platform/windows/window/gamepad.hpp) polls one XInput slot while the window is in the foreground. Losing focus or disconnecting resets held input. When no device is available the host scans at most once per second.

The [Vulkan menu navigator](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/examples/vulkan-menu/host/gamepad.hpp) handles stick thresholds, directional repeat and A/B press edges. The table routes dialog activation and cancellation with `CommandSource::gamepad`. Undo, New Game and Hint use local X/Y/RB press edges during play.

### USB DualSense experiment

At Klondike `626be14`, Windows recognized the USB DualSense (054c:0ce6) as a HID game controller. WinMM reported the D-pad, left stick, face buttons and R1, returned `JOYERR_UNPLUGGED` during disconnection and detected Cross after reconnection. All four `XInputGetState` slots returned `ERROR_DEVICE_NOT_CONNECTED` (1167) throughout. The normal game cannot read this device in that configuration.

A temporary x64 Release build on Windows build 26300 used Kumihimo v0.12.1 (`c1327263`) and the Vulkan menu's [DirectInput adapter](https://github.com/animu-sphere/kumihimo/blob/c1327263/examples/vulkan-menu/host/directinput.hpp). We replaced XInput polling with `DirectInputDevice::read`, normalized the POV and stick with `dualsense_sample` and mapped Cross, Circle, Square, Triangle and R1 to A, B, X, Y and RB. The existing gamepad update handled those samples. This experiment did not change the shipped controls.

- Holding Cross for 2 s drew once (stock 24 to 23). Square restored 24. Two R1 presses showed and cleared the hint. Triangle's New Game action was not tested.
- Holding D-pad right moved focus immediately, repeated after 402 ms and continued at 120–128 ms intervals. The left stick moved focus back with the first repeat after 406 ms.
- Separate Circle presses paused and resumed play with board focus retained.

### Held Circle on reconnect and refocus

**Resolved in v0.12.2.** [Kumihimo #757](https://github.com/animu-sphere/kumihimo/issues/757) closed with [#758](https://github.com/animu-sphere/kumihimo/pull/758) at [48aa71e5](https://github.com/animu-sphere/kumihimo/commit/48aa71e5e4dfee55c1d3640e92baea963bbb700f). DirectInput can return a stale or neutral state immediately after acquisition. The [menu adapter](https://github.com/animu-sphere/kumihimo/blob/321a7ccb/examples/vulkan-menu/host/directinput.hpp) now withholds samples for 250 ms so the navigator can recognize an already held button. A press that starts during this interval also counts as held. The game's XInput path is unchanged.

On v0.12.1, the unmodified menu emitted Cancel before Circle was released on both USB reconnect and Alt+Tab return. The temporary Klondike build read a neutral state followed by Circle 117 ms later on reconnect and 3–5 ms later on refocus. The reconnect resumed a paused game. Both refocus traces showed a pause, though the tester saw no change on the second attempt.

On v0.12.2 (`321a7ccb`), we repeated both scenarios once in the unmodified Release menu on the same USB DualSense. WinMM confirmed Circle stayed down across each transition. The menu logged no Cancel before release and exactly one for each fresh press. The [upstream smoke test](https://github.com/animu-sphere/kumihimo/blob/321a7ccb/examples/vulkan-menu/main.cpp) models the 117 ms delay and checks that only a fresh press after release produces Cancel.

## Borderless fullscreen

F11 changes the Win32 frame and placement while keeping the same window, Vulkan surface and Kumihimo runtime. The [host](../src/platform/windows/window/window.cpp) defers rendering during intermediate size messages. It sends `PointerCancel` before releasing native capture because [table resize](../src/presentation/table.cpp) clears a board drag but does not end a pending HUD press.

The Pause button sends `window.fullscreen`. The host consumes the request after input dispatch so a window resize cannot interrupt Kumihimo's command callback. Both F11 and the button call the same host operation. The host then updates the button label while keeping its ID stable so keyboard and gamepad users can reverse the change without navigating again.

The monitor can have fewer than 800 × 600 logical units at the Windows scale. In fullscreen the host caps the scale at the smaller of pixel width divided by 800 and pixel height divided by 600. Pointer conversion, glyph preparation and rendering use that same scale. The board and HUD receive the resulting logical size through the existing resize path. This follows the [layout contract](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/docs/architecture/layout.md) and [Vulkan menu example](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/examples/vulkan-menu/main.cpp).

Both [Vulkan paths](development.md#compare-vulkan-renderers) passed with synchronization validation on Windows x64 Release, RTX A5000 and Kumihimo v0.12.3. The script drives the host message handler and real window placement, including minimize and restore. Physical F11 delivery, Alt+Tab, taskbar visibility and mixed-DPI monitor transitions remain unverified. The existing API covered the scenario without an upstream request.

## Display scaling

Players should be able to move the game to another display, pause there and resume on the original display. The [Windows smoke script](../src/platform/windows/verification/smoke.cpp) follows the [Kumihimo Vulkan menu example](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/examples/vulkan-menu/main.cpp) and sends `WM_DPICHANGED` to the window. Windows still draws the window frame at the actual monitor DPI, so the script uses that DPI to calculate the suggested outer rectangle.

At 120 DPI the 1100 × 760 client area becomes 880 × 608 logical units. The script checks the hint and first column focus, then clicks Pause. It returns to 96 DPI with a 960 × 640 client area and checks that Resume retains focus and responds to a click. For each click, the script converts a point two logical units inside the inspected left edge to a client pixel using the expected scale. The host converts the pixel center back using its live scale. Keeping these scales independent helps catch stale input mapping.

Both [Vulkan paths](development.md#compare-vulkan-renderers) passed with synchronization validation on Windows x64 Release, RTX A5000 and Kumihimo v0.12.3 (`2a354a5d`). The existing API covered the scenario without a workaround or upstream request. The script injects pointer events at the table boundary after coordinate conversion. Physical mouse delivery, OS selection of the suggested rectangle and transitions between different monitor DPIs remain unverified.

## Inspecting HUD controls during replay

On Kumihimo 92d21c03, the interaction test reads `Runtime::semantic(id)` after input dispatch. When Pause opens, Resume has focus and the underlying Undo button remains in the semantic tree with no enabled actions. After Resume, Undo is enabled again. The test also checks the felt switch's selected state and the victory button's accessible name and focus.

These checks use the existing author IDs. The host [replays table input](development.md#replay-and-measure-a-frame) because the stock, deal and undo history live outside the UI tree. No upstream change is needed for this scenario.

## Pointer ownership across the board and HUD

**Resolved in v0.12.0.** [Kumihimo #747](https://github.com/animu-sphere/kumihimo/issues/747) closed with [#749](https://github.com/animu-sphere/kumihimo/pull/749) at [63c0ce42](https://github.com/animu-sphere/kumihimo/commit/63c0ce424cd90a3cf03499bdc11899bbd8f6200e). The change added guidance and regression tests. Runtime behavior stayed the same.

On 92d21c03, a press through the transparent HUD reached the board. When only the board received the release, the runtime treated the next press with the same pointer ID as part of the unfinished sequence. The first click on Pause after a stock draw did nothing.

The [input guide](https://github.com/animu-sphere/kumihimo/blob/6f669b62/docs/architecture/input.md#sharing-input-with-a-world) supports forwarding events through release or ending the UI sequence when the board takes over. [Table::point](../src/presentation/table.cpp) takes exclusive ownership. It sends one `PointerCancel` with the same pointer ID immediately after an unclaimed press and keeps subsequent moves and release on the board. This cancellation remains required for that routing policy.

On v0.12.0 (6f669b62), the [interaction test](../tests/interaction.cpp) passed both regressions. The first Pause click after drawing from the stock opened the dialog. Dragging a card across Pause left the dialog closed and the drop on the foundation succeeded.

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

### Resolution and felt comparison

The [replay comparison](development.md#compare-replay-workloads) used Windows build 26300, Ryzen 9 7950X, NVIDIA RTX A5000 driver 597.16, MSVC 19.51 x64 Release and Kumihimo v0.12.2 (`321a7ccb`). Each pass used seed 42, full motion, 100% scale, 30 warm-up frames and 3,600 measured frames per configuration. Pass 2 reversed the order. Each cell gives **mean / p95 / maximum** in milliseconds.

| Viewport | Felt | Pass | CPU table | CPU record and submit | GPU |
| --- | --- | ---: | --- | --- | --- |
| 960 × 640 | Shared | 1 | 0.080 / 0.535 / 0.991 | 0.806 / 1.032 / 22.556 | 1.153 / 2.476 / 3.406 |
| 960 × 640 | Shared | 2 | 0.078 / 0.522 / 1.135 | 0.782 / 0.952 / 20.675 | 1.116 / 2.459 / 5.695 |
| 960 × 640 | Independent | 1 | 0.077 / 0.490 / 1.084 | 0.801 / 1.103 / 21.865 | 1.150 / 2.509 / 4.416 |
| 960 × 640 | Independent | 2 | 0.077 / 0.490 / 0.980 | 0.808 / 0.994 / 22.767 | 1.050 / 2.364 / 3.843 |
| 1920 × 1080 | Shared | 1 | 0.082 / 0.553 / 2.999 | 0.786 / 1.026 / 21.803 | 1.615 / 3.013 / 8.084 |
| 1920 × 1080 | Shared | 2 | 0.077 / 0.534 / 0.914 | 0.766 / 0.917 / 26.128 | 1.592 / 3.032 / 7.646 |
| 1920 × 1080 | Independent | 1 | 0.076 / 0.505 / 1.591 | 0.779 / 0.923 / 22.726 | 1.476 / 2.918 / 7.404 |
| 1920 × 1080 | Independent | 2 | 0.078 / 0.529 / 4.582 | 0.767 / 0.929 / 19.432 | 1.488 / 2.860 / 9.838 |

GPU mean and p95 rose at 1080p on both paths. The independent pass had a lower GPU mean in both 1080p runs. Two observations per configuration on one GPU cannot establish a general performance advantage. The GPU interval includes presentation-related waits. Other GPUs remain unverified.

All eight CPU table maxima occurred when opening Pause (phase 16). The recording peaks followed a different pattern. Across 28,800 frames, 137 recording intervals exceeded 10 ms, often separated by 180–183 frames. Queue submission took less than 0.160 ms on every one of those frames. The initial trace split out only submission. Frame order, phase and all three summaries were checked against the traces.

A follow-up shared run at 960 × 640 used the additional preparation, upload and draw timers now in `--trace`. The [host glyph upload loop](../src/platform/windows/render/vulkan_renderer.cpp) accounted for the largest share of all 16 recording intervals above 10 ms. At frame 2189, preparation took 0.063 ms, upload 19.597 ms, drawing 1.174 ms and submission 0.037 ms. The GPU interval was 0.717 ms.

Upload here measures CPU time allocating staging and image memory, expanding coverage, recording copies and binding pages. The trace cannot distinguish these operations or thread scheduling. Profile those calls individually before changing page reuse or filing a Kumihimo issue. No runtime defect was established.

## Evidence and limits

- [Rules tests](../tests/rules.cpp) cover 100 seeded deals, card conservation, stock recycling, legal and illegal moves, automatic reveals, scoring and undo. The shuffle uses the standard library, so identical seeds across toolchains are not guaranteed.
- [Interaction test](../tests/interaction.cpp) drives the real HUD runtime without a window. It covers transparent input, pause and resume, clock separation, undo, dragging over Pause, resize, all 52 foundation moves, a final score of 625 and a new game.
- The Vulkan smoke test passed on an NVIDIA RTX A5000 with synchronization validation. The board and paused dialog were inspected at 960 by 640 and 1100 by 760. The [simulated DPI round trip](#display-scaling) checks layout, focus and pointer mapping. Physical monitor transitions and other GPUs remain unverified.
- The interaction test compares card draw commands before a move and after Undo during travel and reveal. It also changes motion preferences during play. Live Windows settings changes remain unverified.
- The interaction test also finishes a deal with keyboard input and simulated XInput samples. It checks held buttons on connection and refocus, stick drift and repeat. Physical XInput and live device switching remain unverified. See [gamepad navigation](#gamepad-navigation) for the separate USB DualSense experiment.
- The [typography test](../tests/typography.cpp) covers CPU shaping and sample glyph rasterization. Vulkan presentation of production fonts and full Japanese UI coverage remain unverified.
