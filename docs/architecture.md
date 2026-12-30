# Architecture

The game owns the deal and move history. The table owns interaction and elapsed time. Kumihimo displays a projection of that state and emits commands.

Keep authored UI portable. Views, styles, UI logic and UI effects should use Kumihimo types and logical values without naming platform or graphics API types. Hosts and game renderers may use native types and backend-specific shaders freely. When reviewing portability, check whether changing the backend would require editing the UI.

| Location | Responsibility |
| --- | --- |
| [src/game/](../src/game/) | Cards, piles, dealing, legality, scoring and undo |
| [src/presentation/](../src/presentation/) | Interaction, board geometry, hit testing, sprite ordering and atlas identifiers |
| [src/ui/](../src/ui/) | Kumihimo runtime, view loading, signals, diagnostics and command dispatch |
| [ui/](../ui/) | HUD, pause and result dialogs, colors and layout |
| [src/platform/windows/](../src/platform/windows/) | Win32 events, timing, GDI+ card rasterization, Vulkan resources and presentation |
| [tests/](../tests/) | Independent rules and interaction executables |
| [cmake/](../cmake/) | Dependency configuration and formatting targets |
| [licenses/](../licenses/) | Third-party license texts |

## Windows host

Start with [main.cpp](../src/platform/windows/main.cpp) for command-line options and the player profile. [application.cpp](../src/platform/windows/application.cpp) runs the message pump and advances the table. The application releases the renderer before destroying its window so the Vulkan surface never outlives the native window.

| Directory | Responsibility |
| --- | --- |
| [window](../src/platform/windows/window/) | Window creation, native input, controller polling, DPI and fullscreen transitions |
| [render](../src/platform/windows/render/) | Vulkan device, swapchain, frame submission, GPU readback, card atlas and optional felt pass |
| [storage](../src/platform/windows/storage/) | Executable-relative assets and persistent player profile |
| [resources](../src/platform/windows/resources/) | Embedded Windows icon, SVG sources and icon generator |
| [verification](../src/platform/windows/verification/) | Scripted window checks, screenshot scenes and benchmark replay |

## Build boundaries

- `klondike_rules` is a header-only C++20 target. It owns no platform, rendering or UI types.
- `klondike_table` links the rules and Kumihimo core. It produces a draw list with logical coordinates. The interaction test links this library directly.
- `klondike` supplies the Windows host and Vulkan backend. It translates keyboard and XInput controls to table actions, maps pointer coordinates to logical units and presents the draw list.

## A move from press to frame

1. The host captures the mouse and gives the table a normalized event. The HUD gets the first opportunity to claim a press.
2. An unclaimed press starts a board gesture. The table cancels the UI pointer sequence and remembers the picked card. Selection and drag offsets stay outside the board state.
3. On release, the game validates the move. A successful move saves one undo snapshot, moves the run and turns over any newly exposed card.
4. The table updates HUD signals. The board renderer uses the same geometry for drawing and picking, then appends the HUD commands.
5. The host submits changed frames to Vulkan. Resize invalidates the last presentation and updates both the logical viewport and swapchain.

The [independent smoke path](integration.md#independent-felt-pipeline) asks the table to omit the felt and draws that color in a host pipeline before submitting the remaining list. The same table geometry and input routing serve both paths.

For resource lifetime and the pointer cancellation regression, see [Integration notes](integration.md).
