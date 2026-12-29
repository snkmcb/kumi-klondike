# Third-party notices

## Kumihimo

Kumi Klondike uses [Kumihimo](https://github.com/animu-sphere/kumihimo) under the [Apache License, Version 2.0](licenses/Kumihimo.txt). The default revision is pinned in [cmake/Kumihimo.cmake](cmake/Kumihimo.cmake).

- [The Windows host](src/platform/windows/main.cpp) adapts [Kumihimo's Vulkan Game UI example](https://github.com/animu-sphere/kumihimo/blob/92d21c03b1abe41dca1fae2703c65d1da068ffef/examples/game-ui/window/main.cpp). Changes cover Klondike input, HUD composition, the card atlas, timing and smoke tests.
- The Windows build uses Kumihimo core, its Vulkan backend and shaders, the settings starter's Win32 glyph rasterizer and the [Vulkan menu gamepad navigator](https://github.com/animu-sphere/kumihimo/blob/92d21c03/examples/vulkan-menu/host/gamepad.hpp).
- The project uses Kumihimo's clang-format configuration.

For dependencies of the upstream project, see [Kumihimo's third-party notices](https://github.com/animu-sphere/kumihimo/blob/92d21c03b1abe41dca1fae2703c65d1da068ffef/THIRD_PARTY_NOTICES.md).

## System fonts

The Windows host uses locally installed fonts, including Segoe UI and Segoe UI Symbol, to render text and card faces. This repository does not distribute font files.
