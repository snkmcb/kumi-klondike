# Development

Start with the [Windows build](../README.md#build-on-windows). Run the commands below from the repository root. The examples use a multi-configuration Visual Studio generator.

## Use a local Kumihimo checkout

The default build fetches the commit in [Kumihimo.cmake](../cmake/Kumihimo.cmake). To test upstream changes, configure with a source override. This uses the working tree, including uncommitted changes.

```powershell
cmake -S . -B build/local -A x64 -DFETCHCONTENT_SOURCE_DIR_KUMIHIMO=C:/dev/kumihimo
cmake --build build/local --config Release
ctest --test-dir build/local -C Release --output-on-failure
```

Keep separate build directories for the pinned version and local experiments. If shader compilation fails, check that `$env:VULKAN_SDK` and `Get-Command slangc` resolve to the same SDK installation.

## Format C++

The project follows the Kumihimo C++ conventions in [.clang-format](../.clang-format). Use clang-format 23.1.1 for reproducible output. If clang-format is available when CMake configures the build, these targets cover C++ sources and headers under `src/` and `tests/` only.

```powershell
cmake --build build/win --config Release --target format
cmake --build build/win --config Release --target format-check
```

The first command rewrites files. The second reports differences without modifying files. Use four spaces for Kumihimo views and two spaces for CMake.

## Run the rules in isolation

A C++20 compiler and CMake are sufficient. This configuration skips all dependency downloads. It is the default outside Windows.

```powershell
cmake -S . -B build/rules -DKLONDIKE_APP=OFF
cmake --build build/rules --config Release
ctest --test-dir build/rules -C Release --output-on-failure
```

## Check interaction and rendering

The Windows build registers two CTest cases. The rules suite exercises seeded deals and moves. The interaction suite mounts the actual HUD and plays through a known deal three times using pointer events, keyboard input and simulated XInput samples. It requires the configured UI files and runs without a window or GPU device.

```powershell
cmake --build build/win --config Release
ctest --test-dir build/win -C Release --output-on-failure
Push-Location build/win
.\Release\klondike.exe --smoke
Pop-Location
```

The smoke test needs a desktop session, Vulkan and the Khronos validation layer. It replaces `klondike-1.ppm` and `klondike-2.ppm` in the working directory. Inspect the first capture for legible card corners and aligned HUD bars. In the second, check the resized board behind the centered pause dialog. The script also checks a simulated scale change. It does not compare pixels against reference images.

## Refresh the README screenshots

After the [Windows build](../README.md#build-on-windows) is configured, run this command from the repository root when the game’s appearance changes.

```powershell
cmake --build build/win --config Release --target screenshots
```

The target builds the current game, opens a window briefly and reads two 1200 × 800 frames directly from Vulkan at 100% scale. It needs a Windows desktop and Vulkan device. It stages PNGs in `build/win/screenshots/` and copies changed files into `docs/screenshots/` after a successful run. Ordinary builds and smoke tests leave the documentation images alone.

Inspect [gameplay](screenshots/gameplay.png) for legible card corners, the selected five of hearts and the highlighted six of spades. Check the [pause screen](screenshots/paused.png) for a centered dialog, visible focus and matching score and time. Include changed PNGs in the same pull request as the visual change. Keep these paths stable so links continue to work.

The [capture scenario](../src/platform/windows/screenshots.cpp) uses a fixed deal, pointer events and scripted game time. Normal games still use shuffled decks and real time. Update the scenario and README alt text together if the featured interaction changes. Fonts and drivers can affect pixels across machines.
