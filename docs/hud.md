# HUD authoring

Edit [hud.kumihimo](../ui/hud.kumihimo) for widget structure and [hud.style.kumihimo](../ui/hud.style.kumihimo) for shared styles. Both files are copied to the build directory by CMake. Rebuild and restart the game after edits. Runtime hot reload is not enabled.

The game and interaction test mount the same view. [Hud](../src/ui/hud.cpp) resolves the style import by name. If you add another import, update both the resolver and the file list in [CMakeLists.txt](../CMakeLists.txt).

## Inputs

| Name | Type | Source |
| --- | --- | --- |
| `stats` | string | Score and elapsed whole seconds formatted by the host |
| `mode` | string | Draw mode or instructions for the current hint |
| `notice` | string | Latest Undo result, empty when the mode should be shown |
| `paused` | bool | The table has suspended play |
| `won` | bool | The foundations hold all 52 cards |
| `record` | string | Total wins and fastest winning time across launches |

The pause switches write to `blue_felt`, `night` and `large`. The board reads the felt signal directly. The HUD applies the same theme and size on startup and after a switch changes. These settings survive new deals and normal restarts.

## Commands

| Command | Trigger | Action |
| --- | --- | --- |
| `game.pause` | Pause, Resume or closing the pause dialog | Toggle the pause state |
| `game.undo` | Undo | Restore the previous board and score |
| `game.hint` | Hint | Toggle the move preview and footer instructions |
| `game.new` | New Game or closing the result dialog | Replace the deal and reset the clock |

Each command records an action. The table consumes it after dispatch returns. Keep command IDs in sync with the registrations in C++.

## Layout checks

The root stack and its full-height column both use `pointer_through`. Keep this on positioning containers so empty space remains playable. The top and bottom bars occupy 70 and 68 logical units. When changing their heights, review [board geometry](../src/presentation/board.cpp) and the pointer coordinates in [interaction tests](../tests/interaction.cpp).

Run the [interaction and rendering checks](development.md#check-interaction-and-rendering) after editing a view. Verify the stock responds immediately after a HUD click and that dragging across Pause never opens the menu.
