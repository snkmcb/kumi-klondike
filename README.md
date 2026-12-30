# Kumi Klondike

A playable Draw 1 solitaire game for Windows and a reference application for [Kumihimo](https://github.com/animu-sphere/kumihimo). The game owns the cards, rules and input gestures. Kumihimo renders the HUD and dialogs on the same Vulkan device.

[![Kumi Klondike with the five of hearts selected in gold and its legal destination, the six of spades, outlined in mint](docs/screenshots/gameplay.png)](docs/screenshots/gameplay.png)

[View the pause screen with Night theme and Large HUD](docs/screenshots/paused.png) · [Refresh the screenshots](docs/development.md#refresh-the-readme-screenshots)

## Play

Look for the Windows x64 ZIP on [GitHub Releases](https://github.com/snkmcb/kumi-klondike/releases).

With a Windows x64 ZIP, extract the entire archive and run `klondike.exe`. Keep the `ui` and `shaders` folders beside it. Use 64-bit Windows 10 or 11 with the x64 Microsoft Visual C++ v14 Redistributable and a graphics driver providing the Vulkan loader and Vulkan 1.1 or later. The GPU must support windowed presentation and an sRGB swapchain. Playing requires no Vulkan SDK. See [package instructions](docs/development.md#package-for-windows) to build the ZIP.

Press **F11** or choose **Enter fullscreen** on the [pause screen](docs/screenshots/paused.png) to fill the current monitor. Press **F11** again or choose **Exit fullscreen** to restore the previous window size and position or return to maximized mode. Switching keeps a paused game paused and cancels a held click or drag. Each launch starts in a window.

Click the stock to draw one card. When the stock is empty, click it to turn the waste over. You can recycle the waste indefinitely.

Drag a card or a face-up run, or click it and then click a destination. Gold marks the selection. Mint outlines show legal destinations.

Right-click a face-up card to open [Card actions](docs/screenshots/card-menu.png). With a card focused, use **Shift+F10**, the **Menu** key or **LB**. Choose **Select** to highlight legal destinations or **Move to foundation** to play the card immediately when allowed. Use Up and Down to navigate, Enter or A to choose, and Esc or B to dismiss. Clicking outside closes the menu without playing a card.

Click **Hint**, press **H** or tap **RB** on an XInput controller to preview a move. This clears your selection. Select the gold card or run and play it on the mint destination. A mint outline around the stock means draw or recycle. Repeat the shortcut to dismiss the preview. Hints favor uncovering cards and do not guarantee a win.

Click **Step** or press **S** to play one suggested move. **Auto** or the **A** key plays the first move immediately and continues about every half second. Click **Stop**, press **A** again or take over with a board action. Pausing or switching away from the game also stops Auto. During play, **Undo** reverses one action at a time.

All three controls use the same visible information. They favor revealing cards and safe foundation moves, skip pointless king transfers and stop before repeating a stock position without progress. “No hint available” means you may need to try another strategy. Assisted wins count toward the usual records.

You can undo or start another move while cards are moving or turning over. Turn off animation effects in Windows to place cards instantly.

- Build tableau columns downward in alternating colors. Only kings or runs beginning with a king can fill an empty column. Exposed cards turn over automatically.
- Build each foundation upward by suit from ace through king. You can move the top card back to the tableau. Place all 52 cards on the foundations to win. Random deals can be unwinnable.
- Each card on a foundation is worth 10 points. Each revealed tableau card earns 5 points. Moving a card off a foundation removes its 10 points.
- **Undo** or **Ctrl+Z** restores the previous board and score, including any automatic flip. Draws and recycling each count as one action. The bottom bar shows [“Move undone”](docs/screenshots/undo.png) or “Nothing to undo” for five seconds. A hint replaces the message immediately.
- **Pause** or **Esc** pauses play. Click **Resume** or press **Esc** to continue. Time runs from the first successful action to victory, excluding pauses and time minimized. Undo leaves the clock running.
- **New Game** or **Ctrl+N** immediately replaces the current deal and clears undo history during play.

### Appearance and records

Pause to change any of these settings. Each takes effect immediately.

- **Midnight blue felt** switches the board from green to blue.
- **Night theme** gives the HUD navy bars and dark dialogs.
- **Large HUD** enlarges text and buttons without changing card sizes.

The pause and victory screens show your wins and fastest winning time. When you close the game normally, it saves changes to these records and the three appearance settings in `%LOCALAPPDATA%\Kumi Klondike\profile.txt`. Each launch starts a new deal. To reset settings and records, close the game and delete that file.

### Keyboard play

Focus starts on the stock. Press **Enter** or **Space** to draw, select a card or play the selection at the focused pile. A blue outline marks focus. Select the same card again to clear the selection.

Use **Left** and **Right** to cycle through piles in the current row. **Down** from the top row jumps to the corresponding tableau column. Use **Up** and **Down** to choose the first card of a run. **Up** above the first face-up card returns to the top row.

Press **Esc** to pause. Focus starts on **Resume**. Use **Down** and **Up** to move through the settings and back to Resume. **Enter** or **Space** activates the focused control. **Esc** resumes at the same card. On the victory screen these keys start a new deal.

### Gamepad play

Use the **D-pad** or **left stick** on an XInput controller to move the blue outline as with the arrow keys. Hold a direction to repeat. Press **A** to draw, select or play a card. Press **B** to pause.

During play, **X** undoes one action and **Y** immediately starts a new deal, clearing undo history. While paused, move up or down and press **A** to activate the focused control. **B** resumes play. After victory, **A** or **B** starts a new deal.

## Build on Windows

Use CMake 3.25 or newer, Git, Visual Studio with Desktop development with C++, and a Vulkan 1.3 SDK with Slang (`slangc`). Set `VULKAN_SDK` to the installed SDK and put its Bin directory on PATH. Kumihimo v0.12.3 requires Slang 2026.8, included in Vulkan SDK 1.4.350.0.

```powershell
cmake -S . -B build/win -A x64
cmake --build build/win --config Release
ctest --test-dir build/win -C Release --output-on-failure
.\build\win\Release\klondike.exe
```

CMake fetches the [pinned Kumihimo revision](cmake/Kumihimo.cmake) and stages runtime assets beside the executable.

## Project guide

| Guide | Contents |
| --- | --- |
| [Development](docs/development.md) | Local builds, formatting, tests and Vulkan captures |
| [Architecture](docs/architecture.md) | Directory layout, dependencies and state ownership |
| [HUD authoring](docs/hud.md) | View files, style changes, inputs and commands |
| [Kumihimo integration](docs/integration.md) | GPU composition, pointer ownership and upstream findings |
| [Roadmap](docs/roadmap.md) | Playable baseline and long-term goals |
| [Development direction](docs/direction.md) | Design principles, verification and task workflow |
| [Current tasks](docs/current.md) and [backlog](docs/backlog.md) | Work in progress and upcoming experiments |

## Community

See [Contributing](CONTRIBUTING.md) for the development workflow and [Support](SUPPORT.md) for questions and bug reports. Please follow the [Code of Conduct](CODE_OF_CONDUCT.md). For suspected vulnerabilities, use the [security reporting instructions](SECURITY.md).

## License

Kumi Klondike is licensed under the [Apache License, Version 2.0](LICENSE) (`Apache-2.0`). See [Third-party notices](THIRD_PARTY_NOTICES.md) for Kumihimo and the adapted Windows host.
