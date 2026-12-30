# Development

Start with the [Windows build](../README.md#build-on-windows). Run the commands below from the repository root. The examples use a multi-configuration Visual Studio generator.

## Continuous integration

Pull requests and pushes to `main` run [standalone rules](../.github/workflows/ci.yml) with GCC, Clang and MSVC. Setting `KLONDIKE_APP=OFF` skips the Vulkan SDK installation and the Kumihimo download and build.

For changes to the HUD, host or dependency pin, use the local Windows checks below or select **Windows application** and **Run workflow** in GitHub Actions. The [Windows workflow](../.github/workflows/windows.yml) builds Kumihimo from source with MSVC, runs rules and interaction tests, checks the Release ZIP contents and uploads the ZIP as the `windows-x64` artifact. Manual runs never publish a release, even when run on a tag. Smoke tests, screenshots and benchmarks require a desktop and GPU and run locally.

The Windows job verifies the Vulkan SDK 1.4.350.0 installer against the SHA-256 from [LunarG's file list](https://vulkan.lunarg.com/sdk/files.json). When upgrading, update the version and checksum together and check that the bundled `slangc -version` matches the version Kumihimo requires.

### Publish a Windows release

Push a new tag of the form `vMAJOR.MINOR.PATCH` on the tested commit. Each part must contain digits only. For example, after checking the [unpacked ZIP](#package-for-windows) at the intended commit, replace the example version below with the next release version.

```powershell
git tag -a v1.2.3 -m "Kumi Klondike v1.2.3"
git push origin refs/tags/v1.2.3
```

After the Windows job succeeds, a separate job checks that the tag still points to the tested commit and publishes a GitHub Release with generated notes and `Kumi-Klondike-v1.2.3-Windows-x64.zip`. Only that job has write access. Branch pushes, tag deletions and tags with prerelease suffixes skip publication. Use a fresh version for a corrected release.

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

## Package for Windows

After configuring the x64 Visual Studio build, create the Release ZIP and check the unpacked executable from a different working directory. This check uses the Vulkan validation layer. See [Play](../README.md#play) for normal runtime requirements.

```powershell
cmake --build build/win --config Release --target package
$destination = Join-Path $env:TEMP ("Klondike " + [guid]::NewGuid())
Expand-Archive build/win/Kumi-Klondike-Windows-x64.zip $destination
Push-Location $destination
try {
    .\Kumi-Klondike-Windows-x64\klondike.exe --smoke
    if ($LASTEXITCODE) { throw "Packaged game smoke failed" }
} finally { Pop-Location }
```

Inspect the two PPMs in the temporary directory. Repeat with `--smoke-independent` in a separate directory to exercise the felt shaders. The CPack Game component includes the executable, both UI files, compiled shaders, the project license, Kumihimo license and third-party notices. It uses system fonts and relies on the installed Windows and graphics runtimes.

## Update the Windows icon

The game builds from the checked-in [ICO](../src/platform/windows/resources/klondike.ico). To change it, edit the [regular SVG](../src/platform/windows/resources/klondike.svg) and the [simplified SVG](../src/platform/windows/resources/klondike-small.svg) for sizes up to 32 pixels. With Python and `resvg-py==0.6.0` installed, run `python src/platform/windows/resources/render_icon.py` and include the generated ICO with the artwork.

Keep the 32 pixel entry PNG-encoded. The HUD reads that entry from the executable for the emblem beside KUMI KLONDIKE. Inspect the small sizes on light and dark backgrounds. Rebuild the package, extract it into a fresh directory and check the executable in Explorer and the running game in the title bar, taskbar and Alt+Tab. [Refresh the README captures](#refresh-the-readme-screenshots) to check the in-game emblem.

## Refresh the social preview

The [1280 × 640 PNG](assets/social-preview.png) is the upload image for GitHub. The [editable SVG](assets/social-preview.svg) references the Windows icon and the [gameplay screenshot](screenshots/gameplay.png) by relative path. On Windows with Georgia Bold, Segoe UI Semibold and `resvg-py==0.6.0` installed, run `python docs/assets/render_social.py` from the repository root after changing either source.

The SVG positions each title letter individually. Check the gaps between the serifs at thumbnail size. Preview the center 1024 × 512 pixels to simulate losing 10% on every edge. The cards can extend beyond the frame. Keep the emblem, game name and description inside the crop.

## Run the rules in isolation

A C++20 compiler and CMake are sufficient. This configuration skips all dependency downloads. It is the default outside Windows.

```powershell
cmake -S . -B build/rules -DKLONDIKE_APP=OFF
cmake --build build/rules --config Release
ctest --test-dir build/rules -C Release --output-on-failure
```

## Check interaction and rendering

The Windows build registers two CTest cases. The rules suite exercises seeded deals and moves. The interaction suite mounts the actual HUD and plays through a known deal three times using pointer events, keyboard input and simulated XInput samples. It also saves a temporary profile, restores it into a fresh table and checks the switches, rendered record and recovery from invalid files. It requires the configured UI files and runs without a window or GPU device. Smoke tests, screenshots and benchmarks ignore the player profile.

```powershell
cmake --build build/win --config Release
ctest --test-dir build/win -C Release --output-on-failure
Push-Location build/win
.\Release\klondike.exe --smoke
Pop-Location
```

Both smoke paths briefly enter borderless fullscreen and minimize and restore the window. They exercise F11 with key repeat, normal and maximized placement, simulated high DPI, pointer cancellation, hint retention, modal focus and Undo. For a manual check, hold a card during F11, release over a legal destination and confirm the move was cancelled. Alt+Tab away and back while paused, then click Resume. Repeat on another monitor with a different scale.

The smoke test needs a desktop session, Vulkan and the Khronos validation layer. It replaces `klondike-1.ppm` and `klondike-2.ppm` in the working directory. Inspect the first capture for legible card corners and aligned HUD bars. In the second, check the resized board behind the centered pause dialog. The script also checks a simulated scale change. It does not compare pixels against reference images.

### Compare HUD text shaping

Use a separate Windows build with HarfBuzz 10.2.0 and FreeType 2.13.3 installed for x64. The example uses an existing vcpkg installation. Adjust the toolchain path for your machine. The normal build skips these dependencies.

```powershell
cmake -S . -B build/fonts -A x64 -DKUMIHIMO_BUILD_FONTS=ON -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build/fonts --config Release
ctest --test-dir build/fonts -C Release -V -R "^typography$"
```

The [typography test](../tests/typography.cpp) reads Noto Sans Regular and Noto Sans JP Regular from the pinned Kumihimo checkout's `tests/fixtures/fonts`. It requires no installed system fonts, window or GPU. It checks the missing glyph warning for `Aス` with only the Latin face selected, enables Japanese fallback, checks both face IDs and rasterizes both glyphs. It also compares the `fi` ligature and prints the score position and width in logical units for each shaper.

The test runs both HUD sizes at 800 × 600, 880 × 608, 960 × 640 and 1100 × 760. Inspect the [results](integration.md#hud-text-shaping) alongside the test output. The test requires the win record to fit on one line in both the pause and victory dialogs. It also checks text bounds, guidance, dialog titles and focus. It cannot detect clipping inside a widget or judge pixel legibility.

The same test exercises [English and Japanese labels](integration.md#switching-hud-labels) with Noto Sans and its Japanese fallback. It clicks Pause, switches the labels while Resume has focus, clicks Resume and repeats in the other direction. Compare the printed button and guidance widths at each size. The test checks semantic names, single-line glyph runs, space between the bottom controls and pointer activation two logical units inside each button's left edge.

### Compare Vulkan renderers

Run `cmake --build build/win --config Release --target compare-renderers` on the same desktop used for smoke testing. The target runs `--smoke` and `--smoke-independent` with synchronization validation. Both use seed 42, full motion and 100% initial scale. The second run draws the felt with the host's [Slang shader](../src/platform/windows/render/felt.slang). Normal play uses the shared renderer.

The target compares both PPM pairs byte for byte under `build/win/composition/{shared,independent}/`. Inspect the focused first column at 960 × 640 and the paused board at 1100 × 760. After the captures, both runs send synthetic `WM_DPICHANGED` messages. At 125% they check the 880 × 608 logical viewport, hint and board focus, then click Pause. Back at 100% they check the 960 × 640 viewport and Resume focus, then click Resume. See [display scaling](integration.md#display-scaling) for the limits of this test. See the [composition results](integration.md#independent-felt-pipeline) for device coverage.

## Replay and measure a frame

Run `.\build\win\Release\klondike.exe --benchmark` from the repository root with a desktop session and a graphics queue that supports Vulkan timestamps. Leave the window at its initial size (960 × 640 by default). The host uses 100% scale, full motion and a fixed 1/60 second step. It skips validation and forces a submission even when the picture stays the same.

The [input script](../src/platform/windows/verification/benchmark.hpp) starts with seed 42. Each 30-frame cycle draws a card, requests a hint, pauses, resumes and undoes the draw. The interaction test runs the same sequence without a GPU and checks modal focus, command availability and board restoration. Use the same C++ standard library for comparisons because `std::shuffle` can produce different deals across implementations.

The first 30 frames warm up the renderer and are excluded from every measurement. Choose one run length per invocation.

| Command | Measured cycles | Measured frames |
| --- | ---: | ---: |
| `.\build\win\Release\klondike.exe --benchmark` | 5 | 150 |
| `.\build\win\Release\klondike.exe --benchmark-long` | 120 | 3,600 |

The longer run covers 60 seconds of simulated input. Wall time depends on presentation and device speed. Each interval below has its own mean, 95th percentile and maximum in milliseconds. The p95 is the 143rd or 3,420th value in ascending order for the short or long run, respectively. The maxima can come from different frames.

| Measurement | Included work |
| --- | --- |
| CPU table | Scripted input, game and HUD updates, draw list construction |
| CPU record and submit | Command recording, glyph preparation and queue submission after image acquisition |
| GPU | Vulkan timestamps from the start of the upload command buffer through the end of the board and HUD pass, including any queue wait for the image |

CPU values are wall times and exclude explicit fence waits, image acquisition and presentation. The benchmark waits for each frame to finish before reusing its queries. Compare runs on the same device and build configuration. The intervals can overlap, so adding them will not predict gameplay FPS.

### Compare replay workloads

Either run length accepts the following options after the mode. Combine them to reproduce the [resolution and felt comparison](integration.md#resolution-and-felt-comparison).

| Option | Effect |
| --- | --- |
| `--1080p` | Request a 1920 × 1080 client area. The run fails if the swapchain does not match. |
| `--independent` | Draw the felt with the host pipeline. Cards and HUD still use the shared renderer. |
| `--trace` | Print CSV rows between the device line and the three summary lines after the last frame. |

Run each combination twice, reversing the order on the second pass. Keep tracing consistent because it adds three clock reads inside the recording interval.

```powershell
$game = '.\build\win\Release\klondike.exe'
foreach ($pass in 1, 2) {
    $order = if ($pass -eq 1) { 0..3 } else { 3..0 }
    foreach ($case in $order) {
        $options = @('--benchmark-long', '--trace')
        if ($case -ge 2) { $options += '--1080p' }
        if ($case % 2) { $options += '--independent' }
        $log = & $game @options
        if ($LASTEXITCODE) { throw "Replay failed on pass $pass, case $case" }
        $log | Set-Content "build/replay-$pass-$case.log"
        $log[-3..-1]
        $log -match '^(frame|[0-9]+),' | ConvertFrom-Csv |
            Sort-Object { [double]$_.record_and_submit_ms } -Descending | Select-Object -First 1
    }
}
```

Frame numbers start at 30 after warm-up. Phase is the zero-based frame within a cycle. Draw, hint, pause, resume and undo occur at phases 0, 12, 16, 24 and 27.

The four CPU intervals below sum to `record_and_submit_ms` on each row, subject to rounding. All include time the thread spent descheduled. Compare values on the same frame before attributing a peak to one interval.

| Column | CPU work |
| --- | --- |
| `prepare_ms` | Reset and begin command buffers, set up timestamps and prepare the glyph atlas |
| `upload_ms` | Allocate, fill and bind glyph pages and record transfer commands |
| `draw_ms` | Record the felt, cards and HUD, finish command buffers and reset the fence |
| `submit_ms` | Call and check `vkQueueSubmit` |

## Refresh the README screenshots

After the [Windows build](../README.md#build-on-windows) is configured, run this command from the repository root when the game’s appearance changes.

```powershell
cmake --build build/win --config Release --target screenshots
```

The target builds the current game, opens a window briefly and reads four 1200 × 800 frames directly from Vulkan at 100% scale. It needs a Windows desktop and Vulkan device. It stages PNGs in `build/win/screenshots/` and copies changed files into `docs/screenshots/` after a successful run. Ordinary builds and smoke tests leave the documentation images alone.

Inspect [gameplay](screenshots/gameplay.png) for legible card corners, the selected five of hearts and the highlighted six of spades. Check the [pause screen](screenshots/paused.png) for a centered dialog, visible Resume focus, matching score and time and an Enter fullscreen button below Large HUD. After Resume, check the [Undo notice](screenshots/undo.png) for “Move undone” in the bottom bar with the same theme and HUD size. Check [Card actions](screenshots/card-menu.png) beside the ten of diamonds with Select focused and Move to foundation disabled. Include changed PNGs in the same pull request as the visual change. Keep these paths stable so links continue to work.

The [capture scenario](../src/platform/windows/verification/screenshots.cpp) uses a fixed deal, pointer events and scripted game time. After the gameplay capture it uses keyboard input to enable Night theme and Large HUD and return focus to Resume. Normal games still use shuffled decks and real time. Update the scenario and README alt text together if the featured interaction changes. Fonts and drivers can affect pixels across machines.
